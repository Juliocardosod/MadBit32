#ifndef MADBIT_CALENDAR_CONFIG_H
#define MADBIT_CALENDAR_CONFIG_H

#include <Arduino.h>

// As credenciais ficam em include/GoogleCalendarCredentials.h, arquivo local
// ignorado pelo Git e compilado junto com o firmware.
#if defined(__has_include)
#if __has_include("GoogleCalendarCredentials.h")
#include "GoogleCalendarCredentials.h"
#endif
#endif

#ifndef MADBIT_GOOGLE_CALENDAR_CREDENTIALS_INCLUDED
static const char GOOGLE_CALENDAR_ENDPOINT[] = "";
static const char GOOGLE_CALENDAR_KEY[] = "";
#endif

// Ativa por padrao; pode ser desativada em Configuracoes > Rotinas.
// Intervalo: 1 a 60 min.
static const bool GOOGLE_CALENDAR_ENABLED = true;
static const uint8_t GOOGLE_CALENDAR_INTERVAL_MINUTES = 5;

#endif
