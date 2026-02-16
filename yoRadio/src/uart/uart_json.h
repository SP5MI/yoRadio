/*
 * uart_json.h
 * 
 * Moduł wysyłający status yoRadio przez UART w formacie JSON
 * Zamiast wyświetlaczy LCD/OLED, dane są wysyłane przez UART
 * do zewnętrznego kontrolera (np. Arduino Pro 5V + VFD 16x1)
 * 
 * Autor: Claude AI Assistant  
 * Data: 2025-02-16
 * Projekt: yoRadio FM/Internet hybrid
 * Licencja: GPL-3.0 (zgodnie z yoRadio)
 */

#ifndef UART_JSON_H
#define UART_JSON_H

#include <Arduino.h>
#include <HardwareSerial.h>
#include "common.h"

// Konfiguracja z myoptions.h lub domyślne wartości
#ifndef UART_JSON_BAUD
#define UART_JSON_BAUD 115200
#endif

#ifndef UART_JSON_TX_PIN
#define UART_JSON_TX_PIN 43
#endif

#ifndef UART_JSON_RX_PIN  
#define UART_JSON_RX_PIN 44
#endif

// Długość buforów
#define JSON_BUFFER_SIZE 384
#define MAX_STATION_NAME 48
#define MAX_TITLE_LENGTH 96
#define MAX_RDS_PS 9
#define MAX_RDS_RT 65

// Typ trybu pracy
enum RadioMode {
    MODE_YORADIO = 0,
    MODE_FM = 1
};

// Status odtwarzania
enum PlayStatus {
    PLAY_STOPPED = 0,
    PLAY_PLAYING = 1,
    PLAY_BUFFERING = 2,
    PLAY_ERROR = 3
};

class UartJson {
private:
    HardwareSerial* uart;
    RadioMode currentMode;
    PlayStatus currentPlayStatus;
    displayMode_e currentDisplayMode;
    
    // Cache ostatnich wartości (throttling - nie wysyłaj duplikatów)
    char lastStation[MAX_STATION_NAME];
    char lastTitle[MAX_TITLE_LENGTH];
    uint8_t lastVolume;
    uint16_t lastBitrate;
    float lastFrequency;
    char lastRdsPs[MAX_RDS_PS];
    char lastRdsRt[MAX_RDS_RT];
    uint8_t lastRssi;
    
    unsigned long lastSendTime;
    unsigned long lastVolumeSendTime;
    const unsigned long sendInterval = 300;       // Wysyłaj co 300ms
    const unsigned long volumeSendInterval = 100; // Volume szybciej
    
    bool forceNextSend;
    
    // Pomocnicze funkcje
    void escapeJson(const char* input, char* output, size_t maxLen);
    bool hasChanged();
    void sendJson(const char* json);
    
public:
    UartJson();
    
    // Inicjalizacja
    void begin();
    void begin(uint32_t baud, int8_t tx_pin, int8_t rx_pin);
    
    // Główna funkcja wysyłająca status
    void sendStatus();
    
    // Settery dla danych do wysłania
    void setStation(const char* station);
    void setTitle(const char* title);
    void setVolume(uint8_t volume);
    void setBitrate(uint16_t bitrate);
    void setFrequency(float frequency);
    void setRdsPs(const char* ps);
    void setRdsRt(const char* rt);
    void setRssi(uint8_t rssi);
    void setPlayStatus(PlayStatus status);
    void setDisplayMode(displayMode_e mode);
    
    // Ustawienia trybu
    void setMode(RadioMode mode);
    RadioMode getMode();
    
    // Wymuszenie wysłania (ignoruje throttling)
    void forceSend();
    
    // Periodic update - wywołuj w loop()
    void update();
};

// Globalna instancja
extern UartJson uartJson;

#endif // UART_JSON_H
