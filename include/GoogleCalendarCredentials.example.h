#ifndef MADBIT_GOOGLE_CALENDAR_CREDENTIALS_H
#define MADBIT_GOOGLE_CALENDAR_CREDENTIALS_H

#define MADBIT_GOOGLE_CALENDAR_CREDENTIALS_INCLUDED

// Configuracao:
// 1. Implante google_calendar/Code.gs como Web App do Apps Script.
// 2. Use a URL terminada em /exec como GOOGLE_CALENDAR_ENDPOINT.
// 3. Defina CALENDAR_DEVICE_KEY nas propriedades do script e use a mesma
//    chave em GOOGLE_CALENDAR_KEY.
// 4. Copie este arquivo para GoogleCalendarCredentials.h e preencha os valores.
// O arquivo final e ignorado pelo Git, mas as credenciais ficam no firmware.
// Nao publique esse arquivo nem um binario compilado com sua chave.
static const char GOOGLE_CALENDAR_ENDPOINT[] =
    "https://script.google.com/macros/s/SEU_DEPLOYMENT_ID/exec";
static const char GOOGLE_CALENDAR_KEY[] = "SUA_CHAVE_DO_CALENDAR_DEVICE_KEY";

#endif
