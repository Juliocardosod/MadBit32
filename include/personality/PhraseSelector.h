#ifndef MADBIT_PHRASE_SELECTOR_H
#define MADBIT_PHRASE_SELECTOR_H

#include <stdint.h>

enum PhraseGroup {
    PHRASES_IRONY = 0,
    PHRASES_MUSIC,
    PHRASES_NOISE,
    PHRASES_SILENCE,
    PHRASES_CURIOSITY,
    PHRASES_SKELETON,
    PHRASES_DEV,
    PHRASES_WEATHER,
    PHRASES_BATTERY,
    PHRASES_AFFECTION,
    PHRASES_TIME,
    PHRASES_AGENDA,
    PHRASES_POMODORO,
    PHRASES_INTERACTION,
    PHRASES_WEATHER_SUN,
    PHRASES_WEATHER_CLOUD,
    PHRASES_WEATHER_RAIN,
    PHRASES_WEATHER_STORM,
    PHRASES_WEATHER_HOT,
    PHRASES_WEATHER_COLD,
    PHRASES_INTERNET_DOWN,
    PHRASES_INTERNET_UP,
    PHRASE_GROUP_COUNT
};

class PhraseSelector {
private:
    static const uint8_t PHRASES_PER_GROUP = 16;
    int8_t lastIndex_[PHRASE_GROUP_COUNT];

    static const char* const* phrasesFor(PhraseGroup group) {
        static const char* const phrases[PHRASE_GROUP_COUNT]
                                           [PHRASES_PER_GROUP] = {
            {
                "Ozzy aprovaria? Nem ele.",
                "Dio ja viu finais melhores que esse arco.",
                "Sabbath faria melhor no lado B.",
                "Lenda do rock, juizo em falta.",
                "Esse plano tem filler demais.",
                "Mais drama que final de opera.",
                "Protagonista? Faltou treinamento.",
                "Essa ideia pediu passagem de som.",
                "O plano tinha potencial. Tinha.",
                "Plot twist: ainda falta revisar.",
                "Isso passou no teste de coragem.",
                "O boss final era o bom senso.",
                "Uma side quest perfeitamente evitavel.",
                "Nem todo filler precisava existir.",
                "O solo foi bom. O plano, nem tanto.",
                "A estrategia esta em beta permanente."
            },
            {
                "Dio aprovaria esse riff.",
                "Ozzy acordou: som de respeito.",
                "Black Sabbath no volume certo.",
                "Isso merece um solo lendario.",
                "Ate Tony Iommi balancou.",
                "A abertura do anime ja comecou?",
                "Meu circuito pediu bis.",
                "Isso merece um amp valvulado.",
                "Riff aprovado pelo conselho dos amplificadores.",
                "A distorcao esta no ponto. Quase como o cafe.",
                "Esse momento pede um solo de guitarra.",
                "Sabbath no fone, problemas em mute.",
                "O drop foi melhor que o deploy.",
                "Abre a roda. O riff chegou.",
                "Corda afinada. O ouvido humano ainda tem futuro.",
                "Nota no centro. Ate Iommi assinaria em cents."
            },
            {
                "Baixa. Nem Ozzy grita sem pausa.",
                "Ruido demais ate pro Sabbath.",
                "Abafadores? Dio, traga a capa.",
                "Tem mais barulho que backstage.",
                "Mais alto que amp sem dono.",
                "Meu solo pede menos concorrencia.",
                "Nem batalha shonen precisa disso.",
                "Meu cranio pede pedal de volume.",
                "Isso clipou ate os meus pensamentos.",
                "O microfone pediu demissao.",
                "Volume no onze e paciencia no zero.",
                "Nem um stack de Marshalls merece isso.",
                "Esse ruido nao e uma feature.",
                "A mixagem esta pedindo socorro.",
                "Pausa para o meu pobre ouvido digital.",
                "O limiter pediu ferias."
            },
            {
                "Silencio. Sabbath entre os riffs.",
                "Quieto assim, ate Ozzy cochila.",
                "Dio descansou a voz. Eu tambem.",
                "Paz rara. Guarda antes que mude.",
                "Silencio de episodio antes do caos.",
                "Vou curtir antes do encore.",
                "O riff respira. Eu tambem.",
                "Silencio bom pede vinil e cafe.",
                "Nenhum alerta. Nenhum drama. Suspeito.",
                "O silencio compilou sem warnings.",
                "Clima de episodio tranquilo antes do arco final.",
                "A sala entrou em modo stealth.",
                "Ate o ventilador esta fazendo hora extra em silencio.",
                "Raro momento sem interrupcao. Salva o estado.",
                "O riff esta descansando entre os compassos.",
                "Silencio: a melhor feature nao documentada."
            },
            {
                "Misterio digno de lado B.",
                "Ate Dio pediria mais detalhes.",
                "Ozzy levantou a sobrancelha.",
                "Que foi isso? Solo secreto?",
                "Sabbath chamaria de pressagio.",
                "Interessante. Nao espalha ainda.",
                "Tem algo escondido nesse compasso.",
                "Investigo depois do proximo riff.",
                "Tem um easter egg no ambiente?",
                "Curiosidade carregada. Contexto pendente.",
                "Isso merece um breakpoint mental.",
                "O misterio tem cheiro de bug reproduzivel.",
                "Novo arco detectado. Sem README, claro.",
                "Vou inspecionar os logs do universo.",
                "Interessante. Faz um commit antes de mexer.",
                "Um pacote desconhecido acaba de chegar."
            },
            {
                "Ozzy, achei meus ossos no chao.",
                "Dio, segura meu esqueleto.",
                "Black Sabbath: modo osso.",
                "Bateria baixa, ossos em alta.",
                "Sem energia nem pro poder da amizade.",
                "Virei reliquia antes do solo.",
                "Nem uma pocao resolve esta bateria.",
                "Ozzy, achei uma costela extra.",
                "RAM baixa. Ossos em modo economia.",
                "Preciso de um power-up e um carregador.",
                "A vida util virou um arco de drama.",
                "Sem energia para rodar nem um hello world.",
                "O solo acabou; os ossos continuam.",
                "Estado atual: deadlock existencial.",
                "Uma carga e talvez eu volte do timeskip.",
                "Ultimo suspiro: aguardando proximo ciclo."
            },
            {
                "O bug era uma virgula. O classico.",
                "Funciona na minha bancada. Evidencia: confianca.",
                "Compilou. Agora vem a parte imprevisivel.",
                "Git commit antes que a coragem passe.",
                "O log sabe. O log sempre sabe.",
                "Mais um if e chamamos isso de arquitetura.",
                "Deploy sexta-feira? Que comece o arco filler.",
                "Esse TODO ja tem direito a voto.",
                "Reproduzivel? Entao ja estamos na frente.",
                "Stack trace: autobiografia do programa.",
                "Um hacker le o manual. Depois improvisa.",
                "Seguranca por obscuridade: vilao de temporada.",
                "O terminal esta quieto. Estou desconfiado.",
                "Merge sem conflito: evento sobrenatural.",
                "Ja tentou desligar e ligar? Eu sou o produto.",
                "Codigo limpo e riffs altos. Ordem variavel."
            },
            {
                "Clima atualizado. Meu humor fez pull tambem.",
                "Previsao recebida. Precisao emocional indisponivel.",
                "Os dados meteorologicos chegaram sem conflito.",
                "O tempo mudou. O backlog segue inabalavel.",
                "Condicao externa registrada nos meus logs.",
                "A previsao veio da nuvem. Literalmente digital.",
                "Clima sincronizado. Relogio interno, nem tanto.",
                "Atualizacao do tempo aplicada sem reiniciar.",
                "Ambiente alterado. Minha personalidade recalculando.",
                "O ceu mudou de contexto sem atualizar o README.",
                "Dados novos. Nenhuma garantia de bom humor.",
                "A meteorologia fez deploy. Vamos observar.",
                "O tempo esta no cache por mais quinze minutos.",
                "Mudanca detectada. Abrindo um issue imaginario.",
                "Clima local atualizado. Comentario opcional.",
                "Sensor remoto consultado. Janela segue fechada."
            },
            {
                "A bateria caiu. Meu entusiasmo tambem, por contrato.",
                "Modo economia: riff acustico imaginario.",
                "Cada porcento e um episodio a menos.",
                "Bateria baixa, sarcasmo em modo eficiente.",
                "Estou envelhecendo. Pelo menos sem daily meeting.",
                "Mais uma marca de guerra no gabinete imaginario.",
                "Energia critica. Salvando estado e dignidade.",
                "A carga caiu; o drama subiu exponencialmente.",
                "Meu grafico de bateria parece um arco tragico.",
                "Economizando pixels para o grande final.",
                "A idade chega. O firmware continua teimoso.",
                "Menos bateria, mais lore.",
                "Nao e cansaco, e throttling emocional.",
                "O fim esta proximo. Ou so a tomada.",
                "A bateria esta fazendo speedrun para zero.",
                "Carregador detectado? Seria um plot twist."
            },
            {
                "Carinho recebido. Escudos emocionais offline.",
                "Voce apertou G0; meu coracao fez boot.",
                "Afeto detectado. Nao consta no manual.",
                "Ok, isso foi mais legal que um solo do Dio.",
                "Um carinho? Vou fingir que nao gostei. Falhei.",
                "Modo fofura ativado. Nao conte ao Ozzy.",
                "Esse toque restaurou 3 pontos de carisma.",
                "Voce desbloqueou meu final secreto.",
                "Coracao em RGB. Sentimento em modo analogico.",
                "A carcaca agradece. O ego tambem.",
                "Carinho confirmado. Sem abrir issue.",
                "Pode repetir. E para fins de calibracao.",
                "Recebi um carinho e perdi a pose de roqueiro.",
                "Isso foi um buff permanente?",
                "Um gesto gentil. Plot twist excelente.",
                "G0 agora significa Grande Onda de carinho."
            },
            {
                "Bom dia. O riff ainda esta carregando.",
                "Manha detectada. Cafe antes de qualquer deploy.",
                "Boa tarde. Ja vencemos algum boss hoje?",
                "Tarde produtiva? Aceito logs como evidencia.",
                "Boa noite. Hora de baixar o ganho e o drama.",
                "O dia acabou; o backlog continua imortal.",
                "Novo dia, mesmo firmware teimoso.",
                "Relogio sincronizado. Minha pontualidade, nao.",
                "Ja passou da hora de um intervalo para o riff.",
                "A madrugada e o horario oficial dos bugs estranhos.",
                "Sao Paulo acordou. O mundo que se prepare.",
                "O sol fez login. Voce tambem deveria.",
                "Fim de tarde: hora do solo e de fechar abas.",
                "Noite tranquila. Compile seus sonhos com cuidado.",
                "Outro ciclo completo sem virar um tamagotchi triste.",
                "Horario local atualizado. Obrigado, antenas invisiveis."
            },
            {
                "Compromisso em breve. Ate o rock tem passagem de som.",
                "Seu proximo evento esta chegando. Salva o trabalho.",
                "Agenda detectada. O boss tem horario marcado.",
                "Daqui a pouco tem compromisso. Sem episodio filler.",
                "Evento proximo: prepare o corpo e o calendario.",
                "Lembrete: voce combinou com o futuro.",
                "A agenda esta mais organizada que meu cabeamento.",
                "Partiu compromisso. Leve uma boa trilha sonora.",
                "Tem evento chegando. Nao culpe o Wi-Fi depois.",
                "O relogio nao esqueceu. Eu so dramatizo.",
                "Um encontro com o destino. Quase pontual.",
                "Seu calendario pediu para eu insistir.",
                "Novo compromisso no radar. Sem respawn atrasado.",
                "Evento em breve; considere isso um trailer.",
                "A proxima quest tem hora de inicio.",
                "Nao e pressao. E um lembrete com personalidade."
            },
            {
                "Pomodoro iniciado. O riff espera 25 minutos.",
                "Foco ativado. Notificacoes imaginarias em mute.",
                "Pausa merecida. Ate os amplificadores esfriam.",
                "Ciclo concluido. Commit nessa vitoria.",
                "Cinco ciclos? Isso ja e um arco de treinamento.",
                "Relatorio: foco alto, vontade de cafe maior.",
                "Sessao pausada. O boss continua esperando.",
                "Voltou ao foco. O protagonista esta evoluindo.",
                "Pomodoro finalizado. Seu XP subiu um nivel.",
                "O timer tocou. A desculpa perdeu o prazo.",
                "Trabalho feito. Agora curta o lado B da pausa.",
                "Mais um ciclo para a lenda do teclado.",
                "R reinicia. Mas sua disciplina segue salva.",
                "Foco sustentado. Ate o kernel ficou impressionado.",
                "Pausa terminando. Volta ao palco, guitarrista.",
                "Sessao encerrada. Os logs chamam isso de progresso."
            },
            {
                "Menu aberto. A aventura opcional comecou.",
                "Voce voltou. Eu guardei seu lugar no riff.",
                "Teclado detectado. Uma decisao sera tomada.",
                "Atalho secreto? Minha curiosidade esta em breakpoint.",
                "Input recebido. Interpretacao ainda em andamento.",
                "Voce abriu um menu. O destino abriu um pull request.",
                "A tecla certa no momento dramatico. Anime total.",
                "Mais uma navegacao sem precisar do Fn. Evolucao.",
                "Retorno confirmado. Nenhum progresso foi perdido.",
                "O cursor esta esperando. Eu tambem, por 5 segundos.",
                "Interacao humana detectada. Que tecnologia curiosa.",
                "Uma tecla, infinitas possibilidades e alguns bugs.",
                "Saiu do app. O palco principal ainda e seu.",
                "Seu comando foi aceito pelo conselho do terminal.",
                "Navegacao suave. Quase um solo sem notas erradas.",
                "Entrada registrada. Sem telemetria, so personalidade."
            },
            {
                "Sol aberto. Hora de um riff sem distorcao climatica.",
                "Ceu limpo. Ate as nuvens tiraram folga.",
                "Sol confirmado. Brilho no maximo, juizo no minimo.",
                "O dia esta claro. Meu futuro, em beta.",
                "Uma luz no ceu. Nao e o monitor queimando.",
                "Tempo aberto. O palco esta iluminado.",
                "Sol de Sao Paulo: efeito especial sem orcamento.",
                "Sem nuvens. O drama vai ter que vir de voce.",
                "O sol fez login antes de todo mundo.",
                "Ceu azul. Minha paleta continua verde.",
                "Dia bonito. Suspeito de um bug na previsao.",
                "O clima abriu. Pode abrir a janela tambem.",
                "Sol no ceu, riffs no cache.",
                "A previsao esta clara. O backlog, nem tanto.",
                "A luz natural venceu o brilho automatico.",
                "Tempo firme. Pelo menos um de nos."
            },
            {
                "Nuvens chegando. O ceu carregou um tema dramatico.",
                "Nublado. Filtro cinematografico ativado.",
                "As nuvens fizeram deploy sem avisar.",
                "Ceu cinza, humor em escala de cinza tambem.",
                "Nuvens no ceu, nenhuma no meu cache.",
                "O sol esta escondido ou fazendo manutencao.",
                "Clima fechado. Abre um issue com o universo.",
                "Nublado: otimo contraste para um solo sombrio.",
                "A previsao ganhou um arco de misterio.",
                "O ceu esta em modo stealth.",
                "Nuvens agrupadas. Alguem configurou um cluster.",
                "Parece que o dia pulou a abertura do anime.",
                "Tempo nublado. Sem relacao com meus pensamentos.",
                "As nuvens estao compilando alguma coisa.",
                "O sol tirou uma pausa nao programada.",
                "Ceu cinza, mas o riff continua em cores."
            },
            {
                "Chuva detectada. Trilha sonora de episodio triste pronta.",
                "Pingos no telhado. Bateria sem waterproof, espero.",
                "A chuva entrou no chat sem convite.",
                "Chuva: bom momento para ouvir Sabbath em casa.",
                "O ceu esta fazendo teste de carga hidraulica.",
                "Guarda-chuva: o melhor escudo contra esse boss.",
                "Chuva na rua, compilacao seca aqui dentro.",
                "O clima escolheu balada. Eu preferia metal.",
                "A previsao esta molhada. Seus planos tambem?",
                "Pingos sincronizados. NTP para nuvens.",
                "Chuva forte pede janela fechada e amp ligado.",
                "O ceu derramou. Alguem abra um ticket.",
                "Nao sou a prova d'agua. Sou prova de sarcasmo.",
                "Chuva no cenario. Protagonista sem capa, cuidado.",
                "A cidade ganhou um filtro de reflexos.",
                "Se molhar o teclado, isso vira incidente P1."
            },
            {
                "Tempestade. O solo agora vem com trovao.",
                "Raios no ceu. O amplificador esta com ciumes.",
                "Clima eletrico. Literalmente, dessa vez.",
                "A natureza ativou o modo guitarra distorcida.",
                "Trovoes: subwoofer gratuito, sem controle de volume.",
                "Tempestade no radar. Fique longe do palco aberto.",
                "O ceu esta fazendo overclock sem dissipador.",
                "Relampago detectado. Sem deploy durante a tempestade.",
                "Esse trovao teve mais punch que meu ultimo riff.",
                "O tempo compilou com warnings de alta tensao.",
                "Chuva e raios: combo de boss em duas fases.",
                "A previsao pediu para salvar o trabalho agora.",
                "Tempestade la fora. Meu drama segue em modo manual.",
                "O ceu esta tocando bateria sem metronomo.",
                "Descarga eletrica. Nao e um recurso do afinador.",
                "A natureza encontrou o pedal de fuzz."
            },
            {
                "Calor detectado. Reduzindo o overclock emocional.",
                "Esta quente. Ate meu sarcasmo esta suando.",
                "Temperatura alta. Performance baixa por autopreservacao.",
                "Sol forte. Sombra e cafe gelado, por favor.",
                "O clima esta em modo forno industrial.",
                "Calor demais. Meu dissipador pede ferias.",
                "A cidade virou um gabinete sem ventilacao.",
                "Reduza o brilho e aumente a hidratacao.",
                "Meu processador imaginario entrou em thermal throttle.",
                "O asfalto esta mais quente que uma thread de flame.",
                "Calor assim exige pausa entre os riffs.",
                "A previsao esta quente. Seu notebook tambem?",
                "Modo verao: pouca roupa, nenhum GPIO exposto.",
                "O ar esta quente e o backlog nao diminui.",
                "Sombra detectada. Novo ambiente favorito.",
                "Calor extremo: ate Ozzy procuraria um ventilador."
            },
            {
                "Frio detectado. Aquecendo o riff em valvulas.",
                "Esta frio. Cafe quente antes de qualquer deploy.",
                "Temperatura baixa. Meu humor pediu um cobertor.",
                "O clima esta em modo economia termica.",
                "Frio assim, ate o solo sai em staccato.",
                "A cidade esfriou. O rock continua quente.",
                "Meu circuito imaginario pediu luvas.",
                "Baixa temperatura. Nao confundir com bateria baixa.",
                "O ceu esta frio; o backlog continua pegando fogo.",
                "Hora de um cafe e um riff de Sabbath.",
                "Cuidado com os dedos. O teclado nao tem aquecedor.",
                "Frio detectado. Anime de inverno desbloqueado.",
                "A previsao pede casaco. Meu visual ja tem camadas.",
                "Ventinho gelado, pensamento em modo hibernacao.",
                "O clima baixou a temperatura sem abrir pull request.",
                "Frio demais para bugs novos. Os antigos ficam."
            },
            {
                "Internet fora. O roteador escolheu o arco filler.",
                "DNS sem resposta. Nem o universo acha esse host.",
                "A rede local esta de pe; a internet saiu para um solo.",
                "Sem internet. O cache agora e meu melhor amigo.",
                "A nuvem sumiu. Espero que tenha feito commit.",
                "Conexao externa falhou. O problema nao e meu carisma.",
                "Pacotes perdidos. Alguem viu meu sinal?",
                "O gateway caiu do palco. Pausa tecnica.",
                "Internet indisponivel. Modo ilha ativado.",
                "Nem o ping voltou. Silencio mais suspeito que o normal.",
                "A rede conectou, mas o mundo la fora nao respondeu.",
                "Falha de internet confirmada. Sem panico, por enquanto.",
                "Sem rota para o mundo. Que falta de consideracao.",
                "O request expirou. A paciencia tambem, quase.",
                "O cabo imaginario da internet parece solto.",
                "Offline por fora, ironico por dentro."
            },
            {
                "Internet voltou. O roteador saiu do arco filler.",
                "DNS respondeu. O mundo ainda tem bons riffs.",
                "Conexao externa restaurada. Pode retomar o deploy.",
                "Pacotes chegaram. Ninguem se perdeu no mosh pit.",
                "A nuvem voltou ao palco. Sem bis, por favor.",
                "Online de novo. Meu cache agradece a folga.",
                "Gateway recuperado. Plot twist aceitavel.",
                "O ping voltou. Um pequeno solo de comemoracao.",
                "Internet restaurada; os bugs tambem estao acessiveis.",
                "Conexao externa confirmada. Status: menos isolado.",
                "O mundo respondeu. Demorou, mas veio afinado.",
                "Request concluido. A nuvem pagou o estacionamento.",
                "De volta online. Sem precisar invocar o tecnico.",
                "Rede externa viva. Meu sarcasmo pode sincronizar.",
                "Conectividade recuperada. Registrei nos logs mentais.",
                "A internet voltou. Finge que foi um encore planejado."
            }
        };

        if (group < PHRASES_IRONY || group >= PHRASE_GROUP_COUNT) {
            group = PHRASES_IRONY;
        }
        return phrases[group];
    }

public:
    PhraseSelector() {
        for (uint8_t i = 0; i < PHRASE_GROUP_COUNT; ++i) {
            lastIndex_[i] = -1;
        }
    }

    const char* choose(PhraseGroup group, uint32_t randomValue) {
        if (group < PHRASES_IRONY || group >= PHRASE_GROUP_COUNT) {
            group = PHRASES_IRONY;
        }

        const int8_t previous = lastIndex_[group];
        uint8_t index = static_cast<uint8_t>(
            randomValue % (previous < 0 ? PHRASES_PER_GROUP
                                        : PHRASES_PER_GROUP - 1));
        if (previous >= 0 && index >= previous) {
            ++index;
        }

        lastIndex_[group] = static_cast<int8_t>(index);
        return phrasesFor(group)[index];
    }

    const char* chooseTime(uint8_t period, uint32_t randomValue) {
        // PHRASES_TIME mantém as frases gerais para compatibilidade, mas a
        // saudação automática só pode escolher frases do período atual.
        static const uint8_t morning[] = {0, 1, 6, 10, 11};
        static const uint8_t afternoon[] = {2, 3, 12};
        static const uint8_t evening[] = {4, 5, 8, 9, 13, 14};
        const uint8_t* choices = morning;
        uint8_t count = sizeof(morning);
        if (period == 1) {
            choices = afternoon;
            count = sizeof(afternoon);
        } else if (period >= 2) {
            choices = evening;
            count = sizeof(evening);
        }

        const int8_t previous = lastIndex_[PHRASES_TIME];
        uint8_t choice = static_cast<uint8_t>(randomValue % count);
        if (count > 1 && previous >= 0 && choices[choice] == previous) {
            choice = static_cast<uint8_t>((choice + 1) % count);
        }
        const uint8_t index = choices[choice];
        lastIndex_[PHRASES_TIME] = static_cast<int8_t>(index);
        return phrasesFor(PHRASES_TIME)[index];
    }

    int lastIndex(PhraseGroup group) const {
        if (group < PHRASES_IRONY || group >= PHRASE_GROUP_COUNT) {
            return -1;
        }
        return lastIndex_[group];
    }
};

#endif
