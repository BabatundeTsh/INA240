#ifndef INA240_H
#define INA240_H

#include <Arduino.h>
#include <math.h>
#include <string.h>

#define VERSION_MAJOR   1
#define VERSION_MINOR   0
#define VERSION_PATCH   0
#define VERSION_STRING  "1.0.0"
#define AU          "Babatunde Tunash"
#define AU_EXPECTED_CRC   0x21A5
#define AU_EXPECTED_LEN   17

#if !defined(INA240_ADC_RESOLUTION_SETTABLE)
  #if defined(ARDUINO_ARCH_SAMD)   || defined(ARDUINO_ARCH_RP2040) \
   || defined(ARDUINO_ARCH_STM32)  || defined(ARDUINO_ARCH_SAM)   \
   || defined(ARDUINO_ARCH_ESP32)
    #define INA240_ADC_RESOLUTION_SETTABLE 1
  #else
    #define INA240_ADC_RESOLUTION_SETTABLE 0
  #endif
#endif

#if !defined(INA240_DEFAULT_ADC_BITS)
  #if INA240_ADC_RESOLUTION_SETTABLE
    #define INA240_DEFAULT_ADC_BITS 12
  #else
    #define INA240_DEFAULT_ADC_BITS 10
  #endif
#endif

class INA240 {
public:
    static constexpr float GAIN_A1 = 20.0f;
    static constexpr float GAIN_A2 = 50.0f;
    static constexpr float GAIN_A3 = 100.0f;
    static constexpr float GAIN_A4 = 200.0f;

    static constexpr uint8_t  DEFAULT_ADC_BITS = INA240_DEFAULT_ADC_BITS;
    static constexpr uint16_t DEFAULT_ADC_MAX  =
        (uint16_t)((1u << INA240_DEFAULT_ADC_BITS) - 1u);

    enum class Mode : uint8_t { Unidirectional, Bidirectional };

    struct Config {
        uint8_t  pin;
        float    shuntOhms;
        float    gain;
        float    vref;
        uint16_t adcMax;
        Mode     mode;
    };

    struct ACConfig {
        float    hysteresisA;
        float    minFreqHz;
        float    maxFreqHz;
        uint8_t  avgPeriods;    // 1..16
        bool     autoZero;
        float    dcTauSec;
        bool     feedFromUpdate;
    };

    INA240();

    bool begin(const Config& cfg);
    bool begin(uint8_t pin, float shuntOhms, float gain,
               float vref, uint16_t adcMax, Mode mode);
    bool begin(uint8_t pin, float shuntOhms, float gain,
               float vref, uint16_t adcMax, bool bidirectional) {
        return begin(pin, shuntOhms, gain, vref, adcMax,
                     bidirectional ? Mode::Bidirectional
                                   : Mode::Unidirectional);
    }
    bool beginDefault(uint8_t pin, float shuntOhms, float gain,
                      float vref = 3.3f,
                      Mode mode = Mode::Bidirectional);
    static void configureADC(uint8_t bits = DEFAULT_ADC_BITS);

    bool    calibrate(uint16_t samples = 200);
    bool    setOffsetCounts(int32_t counts);
    int32_t offsetCounts() const { return _offsetCounts; }

    Mode          mode()          const { return _cfg.mode;         }
    bool          isReady()       const { return _ready;            }
    const Config& config()        const { return _cfg;              }
    float         ampsPerCount()  const { return _ampsPerCount;     }
    float         voltsPerCount() const { return _voltsPerCount;    }

    int32_t readRawCounts(uint8_t samples = 16);
    float   readAmps(uint8_t samples = 16);
    float   readAmpsSigned(uint8_t samples = 16) { return readAmps(samples); }
    float   readAmpsClamped(uint8_t samples = 16);
    float   maxCurrent() const;

    void  startMeasurement(uint8_t samples = 16);
    bool  update();
    bool  hasNewReading();
    bool  hasReading() const { return _hasReading; }
    float getCurrent();
    float getCurrentClamped();

    float ampsFromCounts(int32_t counts) const {
        return (float)(counts - _offsetCounts) * _ampsPerCount;
    }
    float voltsFromCounts(int32_t counts) const {
        return (float)counts * _voltsPerCount;
    }

    bool enableAC(const ACConfig& cfg);
    void disableAC();
    bool acEnabled()  const { return _ac.enabled; }
    void resetAC();
    void resetACStats();
    bool acLocked()   const { return _ac.locked;  }
    bool acActive()   const;
    bool hasNewACLock();

    float    getFrequencyHz()   const;
    float    getPeriodUs()      const;
    float    getACAmplitudeA()  const;
    float    getACPeakA()       const { return getACAmplitudeA(); }
    float    getRMSA()          const;
    float    getDCMeanA()       const { return _ac.dcMean;          }
    uint32_t getACCrossings()   const { return _ac.totalCrossings;  }
    uint8_t  getACPeriodCount() const { return _ac.periodCount;     }

    void feedACSample(int32_t rawCounts);

private:
    Config  _cfg;
    float   _ampsPerCount;
    float   _voltsPerCount;
    int32_t _offsetCounts;
    bool    _ready;

    uint32_t _sampleSum;
    uint8_t  _sampleCount;
    uint8_t  _samplesTarget;
    float    _lastAmps;
    bool     _hasReading;
    bool     _newReading;

    struct ACState {
        bool     enabled;
        bool     feedFromUpdate;
        float    hysteresisA;
        float    minFreqHz;
        float    maxFreqHz;
        uint32_t minPeriodUs;
        uint32_t maxPeriodUs;
        uint32_t timeoutUs;
        uint8_t  avgPeriods;
        bool     autoZero;
        float    dcTauSec;
        uint8_t  phase;
        bool     haveFirstRise;
        uint32_t lastRiseUs;
        uint32_t periods[16];
        uint8_t  periodIdx;
        uint8_t  periodCount;
        bool     locked;
        bool     newLockFlag;
        float    minAC;
        float    maxAC;
        double   ampsSquareSum;
        uint32_t statsCount;
        uint32_t totalCrossings;
        float    dcMean;
        uint32_t lastSampleUs;
    };
    ACState _ac;

    static bool validate(const Config& cfg);
    int32_t     sampleAverage(uint8_t samples);
    void        handleACRisingEdge(uint32_t nowUs);
};

#endif // INA240_H
