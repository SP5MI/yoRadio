/*
 * uart_json.cpp
 * 
 * Implementacja modułu UART JSON dla yoRadio
 * 
 * Autor: Claude AI Assistant
 * Data: 2025-02-16
 * Licencja: GPL-3.0
 */

#include "uart_json.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>

// Globalna instancja
UartJson uartJson;

UartJson::UartJson() {
    uart = &Serial;
    currentMode = MODE_YORADIO;
    currentPlayStatus = PLAY_STOPPED;
    currentDisplayMode = PLAYER;
    lastVolume = 0;
    lastBitrate = 0;
    lastFrequency = 0.0;
    lastRssi = 0;
    lastSendTime = 0;
    lastVolumeSendTime = 0;
    forceNextSend = false;
    
    memset(lastStation, 0, sizeof(lastStation));
    memset(lastTitle, 0, sizeof(lastTitle));
    memset(lastRdsPs, 0, sizeof(lastRdsPs));
    memset(lastRdsRt, 0, sizeof(lastRdsRt));
}

void UartJson::begin() {
    begin(UART_JSON_BAUD, UART_JSON_TX_PIN, UART_JSON_RX_PIN);
}

void UartJson::begin(uint32_t baud, int8_t tx_pin, int8_t rx_pin) {
    // Użyj Serial2 zamiast Serial (Serial jest używany do debugowania)
    uart = &Serial2;
    uart->begin(baud, SERIAL_8N1, rx_pin, tx_pin);
    
    // Wyślij start message
    delay(100);
    uart->println("{\"sys\":\"yoradio_uart_json\",\"ver\":\"1.0\"}");
}

void UartJson::setStation(const char* station) {
    if (!station) return;
    strncpy(lastStation, station, MAX_STATION_NAME - 1);
    lastStation[MAX_STATION_NAME - 1] = '\0';
}

void UartJson::setTitle(const char* title) {
    if (!title) return;
    strncpy(lastTitle, title, MAX_TITLE_LENGTH - 1);
    lastTitle[MAX_TITLE_LENGTH - 1] = '\0';
}

void UartJson::setVolume(uint8_t volume) {
    if (lastVolume != volume) {
        lastVolume = volume;
        lastVolumeSendTime = millis();
        forceNextSend = true;
    }
}

void UartJson::setBitrate(uint16_t bitrate) {
    lastBitrate = bitrate;
}

void UartJson::setFrequency(float frequency) {
    lastFrequency = frequency;
}

void UartJson::setRdsPs(const char* ps) {
    if (!ps) return;
    strncpy(lastRdsPs, ps, MAX_RDS_PS - 1);
    lastRdsPs[MAX_RDS_PS - 1] = '\0';
}

void UartJson::setRdsRt(const char* rt) {
    if (!rt) return;
    strncpy(lastRdsRt, rt, MAX_RDS_RT - 1);
    lastRdsRt[MAX_RDS_RT - 1] = '\0';
}

void UartJson::setRssi(uint8_t rssi) {
    lastRssi = rssi;
}

void UartJson::setPlayStatus(PlayStatus status) {
    currentPlayStatus = status;
}

void UartJson::setDisplayMode(displayMode_e mode) {
    currentDisplayMode = mode;
}

void UartJson::setMode(RadioMode mode) {
    if (currentMode != mode) {
        currentMode = mode;
        forceNextSend = true;
    }
}

RadioMode UartJson::getMode() {
    return currentMode;
}

void UartJson::forceSend() {
    forceNextSend = true;
    sendStatus();
}

void UartJson::escapeJson(const char* input, char* output, size_t maxLen) {
    if (!input || !output || maxLen < 2) return;
    
    size_t i = 0, j = 0;
    while (input[i] && j < maxLen - 2) {
        switch (input[i]) {
            case '"':
            case '\\':
                if (j < maxLen - 3) {
                    output[j++] = '\\';
                    output[j++] = input[i];
                }
                break;
            case '\n':
                if (j < maxLen - 3) {
                    output[j++] = '\\';
                    output[j++] = 'n';
                }
                break;
            case '\r':
                if (j < maxLen - 3) {
                    output[j++] = '\\';
                    output[j++] = 'r';
                }
                break;
            case '\t':
                if (j < maxLen - 3) {
                    output[j++] = '\\';
                    output[j++] = 't';
                }
                break;
            default:
                // Usuń znaki kontrolne (0x00-0x1F)
                if ((unsigned char)input[i] >= 0x20) {
                    output[j++] = input[i];
                }
                break;
        }
        i++;
    }
    output[j] = '\0';
}

void UartJson::sendJson(const char* json) {
    if (uart && json) {
        uart->println(json);
    }
}

void UartJson::sendStatus() {
    unsigned long now = millis();
    
    // Throttling - nie wysyłaj zbyt często (chyba że forceSend)
    if (!forceNextSend) {
        if (now - lastSendTime < sendInterval) {
            return;
        }
    }
    
    char jsonBuffer[JSON_BUFFER_SIZE];
    char escapedStation[MAX_STATION_NAME * 2];
    char escapedTitle[MAX_TITLE_LENGTH * 2];
    
    escapeJson(lastStation, escapedStation, sizeof(escapedStation));
    escapeJson(lastTitle, escapedTitle, sizeof(escapedTitle));
    
    // Status tekst
    const char* statusStr = "stopped";
    switch (currentPlayStatus) {
        case PLAY_PLAYING: statusStr = "playing"; break;
        case PLAY_BUFFERING: statusStr = "buffering"; break;
        case PLAY_ERROR: statusStr = "error"; break;
        default: statusStr = "stopped"; break;
    }
    
    // Display mode tekst
    const char* dspModeStr = "player";
    switch (currentDisplayMode) {
        case VOL: dspModeStr = "volume"; break;
        case STATIONS: dspModeStr = "stations"; break;
        case NUMBERS: dspModeStr = "numbers"; break;
        case LOST: dspModeStr = "lost"; break;
        case SLEEPING: dspModeStr = "sleeping"; break;
        default: dspModeStr = "player"; break;
    }
    
#ifdef UART_JSON_COMPACT
    // Tryb kompaktowy - dla VFD 16x1
    if (currentMode == MODE_YORADIO) {
        snprintf(jsonBuffer, JSON_BUFFER_SIZE,
                 "{\"m\":\"yr\",\"st\":\"%s\",\"ti\":\"%s\",\"v\":%d,\"br\":%d,\"s\":\"%s\"}",
                 escapedStation,
                 escapedTitle,
                 lastVolume,
                 lastBitrate,
                 statusStr);
    } else {
        // MODE_FM
        char escapedPs[MAX_RDS_PS * 2];
        char escapedRt[MAX_RDS_RT * 2];
        escapeJson(lastRdsPs, escapedPs, sizeof(escapedPs));
        escapeJson(lastRdsRt, escapedRt, sizeof(escapedRt));
        
        snprintf(jsonBuffer, JSON_BUFFER_SIZE,
                 "{\"m\":\"fm\",\"f\":%.1f,\"ps\":\"%s\",\"rt\":\"%s\",\"v\":%d,\"rs\":%d,\"s\":\"%s\"}",
                 lastFrequency,
                 escapedPs,
                 escapedRt,
                 lastVolume,
                 lastRssi,
                 statusStr);
    }
#else
    // Tryb pełny - czytelniejszy JSON
    if (currentMode == MODE_YORADIO) {
        snprintf(jsonBuffer, JSON_BUFFER_SIZE,
                 "{\"mode\":\"yoradio\",\"station\":\"%s\",\"title\":\"%s\",\"volume\":%d,\"bitrate\":%d,\"status\":\"%s\",\"dsp\":\"%s\"}",
                 escapedStation,
                 escapedTitle,
                 lastVolume,
                 lastBitrate,
                 statusStr,
                 dspModeStr);
    } else {
        // MODE_FM
        char escapedPs[MAX_RDS_PS * 2];
        char escapedRt[MAX_RDS_RT * 2];
        escapeJson(lastRdsPs, escapedPs, sizeof(escapedPs));
        escapeJson(lastRdsRt, escapedRt, sizeof(escapedRt));
        
        snprintf(jsonBuffer, JSON_BUFFER_SIZE,
                 "{\"mode\":\"fm\",\"freq\":%.1f,\"rds_ps\":\"%s\",\"rds_rt\":\"%s\",\"volume\":%d,\"rssi\":%d,\"status\":\"%s\",\"dsp\":\"%s\"}",
                 lastFrequency,
                 escapedPs,
                 escapedRt,
                 lastVolume,
                 lastRssi,
                 statusStr,
                 dspModeStr);
    }
#endif
    
    sendJson(jsonBuffer);
    lastSendTime = now;
    forceNextSend = false;
}

void UartJson::update() {
    sendStatus();
}
