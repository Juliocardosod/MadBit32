#ifndef PERSONALITY_CONFIG_H
#define PERSONALITY_CONFIG_H

#define PERSONA_NAME          "MadBit32"
#define PERSONA_TAGLINE       "Heavy Metal Companion"

// Pinos do Cardputer / ESP32-S3 (Ajuste o pino do buzzer se usar outra placa)
#define BUZZER_PIN            2

const char* MENSAGENS_SOM_RUIM[] = {
    "Meu escapamento soa melhor que isso.",
    "Abaixa isso antes que meu circuito pife!",
    "Cadê meu abafador de ruído?",
    "Isso não é rock, é agressão aos meus ouvidos."
};

const char* MENSAGENS_PRESENCA[] = {
    "Lá vem ele... trouxe meu café?",
    "Olha quem resolveu dar as caras.",
    "Espero que não vá tocar pagode hoje."
};

const char* MENSAGENS_TRAVESSURA[] = {
    "Ghost Typer BLE ativado no seu PC!",
    "Falso Alarme: Bateria em colapso!",
    "Metrônomo Speed Metal em 280 BPM!"
};

#endif