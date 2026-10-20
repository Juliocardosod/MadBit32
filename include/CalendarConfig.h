#ifndef MADBIT_CALENDAR_CONFIG_H
#define MADBIT_CALENDAR_CONFIG_H

#include <Arduino.h>

// Configure a integracao da Agenda neste arquivo.
// Cole aqui a URL /exec do Web App e o mesmo valor de CALENDAR_DEVICE_KEY
// definido nas Script properties do Google Apps Script.
static const char GOOGLE_CALENDAR_ENDPOINT[] = "https://script.google.com/macros/s/AKfycbyozXEqjuZkH1V95favP7ae8myYzDsE7JmueMNV0A1T2F5e2oRcLkv5PSjHXNI4POtM/exec";
static const char GOOGLE_CALENDAR_KEY[] = "zekLsAvlG2gZ0sPcNiUoh1vF4";

// Ativa por padrao; o menu pode desativar. Intervalo: 1 a 60 min.
static const bool GOOGLE_CALENDAR_ENABLED = true;
static const uint8_t GOOGLE_CALENDAR_INTERVAL_MINUTES = 5;

#endif
