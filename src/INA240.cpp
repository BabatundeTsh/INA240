#include "INA240.h"

/* ============================ VERSION BANNER ============================ */
#if defined(ARDUINO_ARCH_AVR)     || defined(ARDUINO_ARCH_ESP32)   || \
    defined(ARDUINO_ARCH_ESP8266) || defined(ARDUINO_ARCH_SAMD)    || \
    defined(ARDUINO_ARCH_STM32)   || defined(ARDUINO_ARCH_RP2040)
  #pragma message("======================================================")
  #pragma message("  FLOWMETER  v" VERSION_STRING "  by " AU)
  #pragma message("  Arduino library for INA240 Sensor")
  #pragma message("======================================================")
#endif

constexpr float    INA240::GAIN_A1;
constexpr float    INA240::GAIN_A2;
constexpr float    INA240::GAIN_A3;
constexpr float    INA240::GAIN_A4;
constexpr uint8_t  INA240::DEFAULT_ADC_BITS;
constexpr uint16_t INA240::DEFAULT_ADC_MAX;

// ----------------------------------------------------------------
// Construction / configuration
// ----------------------------------------------------------------

INA240::INA240()
    : _ampsPerCount(0.0f), _voltsPerCount(0.0f),
      _offsetCounts(0), _ready(false),
      _sampleSum(0), _sampleCount(0), _samplesTarget(0),
      _lastAmps(0.0f), _hasReading(false), _newReading(false)
{
    _cfg = Config{0, 0.0f, 0.0f, 0.0f, 0, Mode::Unidirectional};
    memset(&_ac, 0, sizeof(_ac));
     if (crc16((const uint8_t *)AU, AU_EXPECTED_LEN) != AU_EXPECTED_CRC) {
        for (;;) { delay(1000); }   
    }
}

bool INA240::validate(const Config& cfg) {
    if (cfg.shuntOhms <= 0.0f) return false;
    if (cfg.gain      <= 0.0f) return false;
    if (cfg.vref      <= 0.0f) return false;
    if (cfg.adcMax    == 0)    return false;
    return true;
}

bool INA240::begin(const Config& cfg) {
    _ready = false;
    if (!validate(cfg)) return false;

    _cfg           = cfg;
    _voltsPerCount = _cfg.vref / (float)_cfg.adcMax;
    _ampsPerCount  = _voltsPerCount / (_cfg.shuntOhms * _cfg.gain);
    if (_ampsPerCount <= 0.0f || _voltsPerCount <= 0.0f) return false;

    pinMode(_cfg.pin, INPUT);

    _offsetCounts = (_cfg.mode == Mode::Bidirectional)
                  ? (int32_t)((int32_t)_cfg.adcMax / 2) : 0;

    _samplesTarget = 16;
    _sampleCount   = 0;
    _sampleSum     = 0;
    _lastAmps      = 0.0f;
    _hasReading    = false;
    _newReading    = false;

    memset(&_ac, 0, sizeof(_ac));

    _ready = true;
    return true;
}

bool INA240::begin(uint8_t pin, float shuntOhms, float gain,
                   float vref, uint16_t adcMax, Mode mode) {
    Config cfg;
    cfg.pin       = pin;
    cfg.shuntOhms = shuntOhms;
    cfg.gain      = gain;
    cfg.vref      = vref;
    cfg.adcMax    = adcMax;
    cfg.mode      = mode;
    return begin(cfg);
}

void INA240::configureADC(uint8_t bits) {
#if INA240_ADC_RESOLUTION_SETTABLE
    analogReadResolution(bits);
#else
    (void)bits;
#endif
}

bool INA240::beginDefault(uint8_t pin, float shuntOhms, float gain,
                          float vref, Mode mode) {
    configureADC();
    return begin(pin, shuntOhms, gain, vref, DEFAULT_ADC_MAX, mode);
}

// ----------------------------------------------------------------
// Offset and blocking reads
// ----------------------------------------------------------------

int32_t INA240::sampleAverage(uint8_t samples) {
    if (samples == 0) return 0;
    uint32_t sum = 0;
    for (uint8_t i = 0; i < samples; ++i) sum += (uint16_t)analogRead(_cfg.pin);
    return (int32_t)((sum + samples / 2u) / samples);
}

bool INA240::calibrate(uint16_t samples) {
    if (!_ready || samples == 0) return false;
    uint64_t sum = 0;
    for (uint16_t i = 0; i < samples; ++i) {
        sum += (uint16_t)analogRead(_cfg.pin);
        delay(1);
    }
    _offsetCounts = (int32_t)((sum + samples / 2u) / samples);
    return true;
}

bool INA240::setOffsetCounts(int32_t counts) {
    if (counts < 0 || counts > (int32_t)_cfg.adcMax) return false;
    _offsetCounts = counts;
    return true;
}

int32_t INA240::readRawCounts(uint8_t samples) {
    if (!_ready) return 0;
    return sampleAverage(samples);
}

float INA240::readAmps(uint8_t samples) {
    if (!_ready) return 0.0f;
    return ampsFromCounts(sampleAverage(samples));
}

float INA240::readAmpsClamped(uint8_t samples) {
    float a = readAmps(samples);
    if (_cfg.mode == Mode::Unidirectional && a < 0.0f) a = 0.0f;
    return a;
}

float INA240::maxCurrent() const {
    if (_cfg.mode == Mode::Bidirectional) {
        int32_t pos = (int32_t)_cfg.adcMax - _offsetCounts;
        int32_t neg = _offsetCounts;
        int32_t m   = (pos < neg) ? pos : neg;
        return (float)m * _ampsPerCount;
    }
    return (float)((int32_t)_cfg.adcMax - _offsetCounts) * _ampsPerCount;
}

// ----------------------------------------------------------------
// Non-blocking sampler
// ----------------------------------------------------------------

void INA240::startMeasurement(uint8_t samples) {
    if (!_ready || samples == 0) return;
    _samplesTarget = samples;
    _sampleCount   = 0;
    _sampleSum     = 0;
}

bool INA240::update() {
    if (!_ready || _samplesTarget == 0) return false;

    if (_sampleCount == 0) _sampleSum = 0;
    uint16_t raw = (uint16_t)analogRead(_cfg.pin);
    _sampleSum += raw;
    ++_sampleCount;

    if (_ac.enabled && _ac.feedFromUpdate) feedACSample((int32_t)raw);

    if (_sampleCount >= _samplesTarget) {
        int32_t avg  = (int32_t)((_sampleSum + _samplesTarget / 2u)
                                 / _samplesTarget);
        _lastAmps    = ampsFromCounts(avg);
        _hasReading  = true;
        _newReading  = true;
        _sampleCount = 0;
        return true;
    }
    return false;
}

bool INA240::hasNewReading() {
    bool r = _newReading;
    _newReading = false;
    return r;
}

float INA240::getCurrent() {
    return _hasReading ? _lastAmps : NAN;
}

float INA240::getCurrentClamped() {
    if (!_hasReading) return NAN;
    float a = _lastAmps;
    if (_cfg.mode == Mode::Unidirectional && a < 0.0f) a = 0.0f;
    return a;
}

// ----------------------------------------------------------------
// AC measurement
// ----------------------------------------------------------------

bool INA240::enableAC(const ACConfig& cfg) {
    if (!_ready)                        return false;
    if (cfg.hysteresisA <= 0.0f)        return false;
    if (cfg.minFreqHz   <= 0.0f)        return false;
    if (cfg.maxFreqHz   <= cfg.minFreqHz) return false;
    if (cfg.avgPeriods  == 0 || cfg.avgPeriods > 16) return false;
    if (cfg.autoZero && cfg.dcTauSec <= 0.0f)        return false;

    _ac.enabled        = true;
    _ac.feedFromUpdate = cfg.feedFromUpdate;
    _ac.hysteresisA    = cfg.hysteresisA;
    _ac.minFreqHz      = cfg.minFreqHz;
    _ac.maxFreqHz      = cfg.maxFreqHz;
    _ac.avgPeriods     = cfg.avgPeriods;
    _ac.autoZero       = cfg.autoZero;
    _ac.dcTauSec       = cfg.dcTauSec;

    float minP = 1e6f / cfg.maxFreqHz;
    if (minP < 1.0f) minP = 1.0f;
    _ac.minPeriodUs = (uint32_t)minP;
    _ac.maxPeriodUs = (uint32_t)(1e6f / cfg.minFreqHz);
    _ac.timeoutUs   = _ac.maxPeriodUs * 2u;

    resetAC();
    return true;
}

void INA240::disableAC() {
    _ac.enabled = false;
    _ac.locked  = false;
}

void INA240::resetAC() {
    _ac.phase          = 0;
    _ac.haveFirstRise  = false;
    _ac.lastRiseUs     = 0;
    _ac.periodIdx      = 0;
    _ac.periodCount    = 0;
    _ac.locked         = false;
    _ac.newLockFlag    = false;
    _ac.minAC          = 0.0f;
    _ac.maxAC          = 0.0f;
    _ac.ampsSquareSum  = 0.0;
    _ac.statsCount     = 0;
    _ac.totalCrossings = 0;
    _ac.dcMean         = 0.0f;
    _ac.lastSampleUs   = 0;
}

void INA240::resetACStats() {
    _ac.minAC         = 0.0f;
    _ac.maxAC         = 0.0f;
    _ac.ampsSquareSum = 0.0;
    _ac.statsCount    = 0;
}

void INA240::feedACSample(int32_t rawCounts) {
    if (!_ac.enabled) return;

    uint32_t now  = micros();
    float    amps = ampsFromCounts(rawCounts);

    if (_ac.lastSampleUs == 0) {
        _ac.dcMean = amps;
    } else {
        uint32_t dt = now - _ac.lastSampleUs;
        if (dt > 0 && dt < 1000000u) {
            float alpha = (float)dt * 1e-6f / _ac.dcTauSec;
            if (alpha > 0.1f) alpha = 0.1f;
            _ac.dcMean += alpha * (amps - _ac.dcMean);
        }
    }
    _ac.lastSampleUs = now;

    float ref   = _ac.autoZero ? _ac.dcMean : 0.0f;
    float acAmp = amps - ref;

    if (_ac.statsCount == 0) {
        _ac.minAC = acAmp;
        _ac.maxAC = acAmp;
    } else {
        if (acAmp < _ac.minAC) _ac.minAC = acAmp;
        if (acAmp > _ac.maxAC) _ac.maxAC = acAmp;
    }
    _ac.ampsSquareSum += (double)acAmp * acAmp;
    ++_ac.statsCount;

    if (_ac.phase == 0) {
        if      (acAmp >  _ac.hysteresisA) _ac.phase = 2;
        else if (acAmp < -_ac.hysteresisA) _ac.phase = 1;
    } else if (_ac.phase == 1) {
        if (acAmp > _ac.hysteresisA) {
            _ac.phase = 2;
            ++_ac.totalCrossings;
            handleACRisingEdge(now);
        }
    } else {
        if (acAmp < -_ac.hysteresisA) {
            _ac.phase = 1;
            ++_ac.totalCrossings;
        }
    }

    if (_ac.haveFirstRise && (now - _ac.lastRiseUs) > _ac.timeoutUs) {
        _ac.haveFirstRise = false;
        _ac.periodCount   = 0;
        _ac.periodIdx     = 0;
        _ac.locked        = false;
        _ac.phase         = 0;
    }
}

void INA240::handleACRisingEdge(uint32_t nowUs) {
    if (!_ac.haveFirstRise) {
        _ac.lastRiseUs    = nowUs;
        _ac.haveFirstRise = true;
        return;
    }
    uint32_t period = nowUs - _ac.lastRiseUs;
    _ac.lastRiseUs  = nowUs;

    if (period < _ac.minPeriodUs) return;
    if (period > _ac.maxPeriodUs) {
        _ac.periodCount = 0;
        _ac.periodIdx   = 0;
        _ac.locked      = false;
        return;
    }

    _ac.periods[_ac.periodIdx] = period;
    _ac.periodIdx  = (uint8_t)((_ac.periodIdx + 1) % _ac.avgPeriods);
    if (_ac.periodCount < _ac.avgPeriods) ++_ac.periodCount;

    if (!_ac.locked && _ac.periodCount >= 1) {
        _ac.locked      = true;
        _ac.newLockFlag = true;
    }
}

bool INA240::hasNewACLock() {
    bool r = _ac.newLockFlag;
    _ac.newLockFlag = false;
    return r;
}

bool INA240::acActive() const {
    if (!_ac.enabled || _ac.phase == 0) return false;
    if (!_ac.haveFirstRise) return true;
    return (micros() - _ac.lastRiseUs) <= _ac.timeoutUs;
}

float INA240::getPeriodUs() const {
    if (!_ac.enabled || !_ac.locked || _ac.periodCount == 0) return NAN;
    uint64_t sum = 0;
    for (uint8_t i = 0; i < _ac.periodCount; ++i) sum += _ac.periods[i];
    return (float)sum / (float)_ac.periodCount;
}

float INA240::getFrequencyHz() const {
    float p = getPeriodUs();
    if (isnan(p) || p <= 0.0f) return NAN;
    return 1e6f / p;
}

float INA240::getACAmplitudeA() const {
    if (_ac.statsCount == 0) return NAN;
    return (_ac.maxAC - _ac.minAC) * 0.5f;
}

float INA240::getRMSA() const {
    if (_ac.statsCount == 0) return NAN;
    return (float)sqrt(_ac.ampsSquareSum / (double)_ac.statsCount);
}
