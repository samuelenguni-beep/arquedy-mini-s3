# Rede, dados e retomada no S3

[Instalar o firmware](TOUCH-S3.md) · [Comandos por tela](FUNCOES.md) · [Servidor na VPS](api/README.md)

## Painel no celular

Toque em **MENU**, abra a página Essenciais e toque em **Painel WiFi**. Aguarde a conexão. No Safari, na mesma rede local, digite http:// seguido do IP exibido. Digite no painel o código de 10 dígitos do pet. Ele muda ao reiniciar. Use somente em Wi-Fi particular de confiança, pois o servidor usa HTTP local. Não encaminhe portas para a internet.

Se não conectar, em Painel WiFi toque em **Criar rede**. Conecte o telefone à rede Arquedy-Config usando o código WiFi mostrado no display. O outro código é para entrar no painel. Use o IP mostrado, abra Sistema e informe uma nova rede de 2,4 GHz. O ponto de acesso dura dez minutos. Se já estiver conectado, **Parar WiFi** desliga a rede e **Ligar WiFi** a reativa. Os dois códigos não fazem parte do backup.

Se houver um SSID no firmware, ele prevalece sobre a rede salva pelo painel. Uma segunda rede opcional (`ARQ_SSID2`/`ARQ_PASSWORD2`) entra se a atual não conectar em 15 s, alternando; a rede salva pelo painel fica como última reserva. Para deixar a rede a cargo do painel, grave o programa com os campos SSID vazios. Em **Sistema**, exporte uma cópia .arq antes de mudar o firmware. A configuração de referência usa atualização USB.

No modo direto, a previsão padrão usa **São Paulo capital**. Para alterar, copie ArquedyMini/Private.h.example para Private.h na mesma pasta. Edite ARQ_CITY com o nome curto em ASCII e ARQ_COORDS com a latitude e longitude decimais da cidade. Mantenha o fuso UTC−3. Use a localização aproximada da cidade. Deixe os campos de Wi-Fi vazios para configurar a rede pelo painel. Nunca publique Private.h nem o binário personalizado.

Para personalizar a saudação do relógio, adicione por exemplo `#define ARQ_USER "Ana"` ao seu `Private.h` local. Use até oito caracteres sem acentos. Sem essa opção, o relógio mostra apenas a saudação.

## Clima, São Paulo FC e notícias

Toque em MENU e escolha Clima, São Paulo FC ou Notícias. Dentro da tela, **Próximo** ou **Próxima** avança, **Atualizar** consulta a fonte e **Início** volta ao rosto. A hora precisa estar ajustada para validar os certificados HTTPS. No modo direto, o ESP32 consulta cada fonte separadamente.

No modo **Clima / API**, a VPS mantém as quatro fontes em cache nos intervalos da tabela. O ESP32 busca o resumo a cada 15 minutos e tenta novamente após 5 minutos em caso de falha. **Atualizar** consulta o resumo completo já disponível na VPS. Configure a localização no arquivo local `api/.env` da VPS. Consulte o [guia da API](api/README.md) para configurar a URL e o token no `Private.h` da placa.

| Tela | Conteúdo | Atualização com Wi-Fi ligado |
| --- | --- | --- |
| Clima | Temperatura atual, condição do céu e três previsões horárias com probabilidade e volume de chuva | 15 min |
| São Paulo FC | Até três próximos jogos e três resultados, com mandante à esquerda e horário de Brasília. **Próximo** alterna os jogos e muda entre as listas | Agenda a cada 6 h e resultados a cada hora |
| Notícias | Quatro destaques recentes do g1 com título e resumo do próprio feed. As páginas de cada notícia avançam a cada 6,2 segundos | 30 min |

O aviso de chuva aparece no rosto quando a próxima hora da previsão indica pelo menos 60% de probabilidade ou 0,2 mm. Há um intervalo mínimo de uma hora entre avisos. Durante o sono fica silencioso. É uma previsão aproximada, sem garantia de chuva. Para acompanhar a chuva durante o dia, use Mesa. No modo Portátil, o Wi-Fi pode ficar desligado por seis horas. O toque em **Atualizar** religa a rede e pede dados novos.

O indicador “Ha 12m” significa que a última leitura tem 12 minutos. Uma falha preserva a leitura anterior em RAM e aparece na tela. Os dados da internet são descartados ao reiniciar. Quando os rádios estão ocupados com pareamento, atualização ou uma consulta, aguarde a conclusão. Em caso de falta de memória, teste a consulta antes de iniciar o Bluetooth. 

**Fontes e privacidade**. [Open-Meteo](https://open-meteo.com/en/docs) fornece as previsões, com [atribuição CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Verifique os termos antes do uso comercial. A consulta envia as coordenadas configuradas para a cidade. A [ESPN](https://www.espn.com.br/futebol/time/_/id/2026/sao-paulo) recebe o código do clube e a temporada. O [g1](https://g1.globo.com/rss/g1/) fornece o RSS. Os provedores veem o IP da conexão. Os pedidos não incluem nome, senha, código do painel ou progresso. As fontes de futebol e notícias podem mudar de formato ou ficar indisponíveis.

## Personalidade

A fase sarcástica dura 10 a 30 minutos, a carinhosa de 2 a 8 e a brincalhona de 5 a 15. O sorteio exclui a fase anterior. A transição de um salvamento antigo que exceder o novo limite ocorre no próximo minuto de uso. Sono, foco, música e reações podem ter prioridade. Animações espontâneas começam a cada 5 a 20 segundos. Insistir em carinhos rápidos pode provocar de 1 a 3 minutos de raiva. Com a falta de atividade, o tédio passa a alternar com momentos de tristeza que se tornam mais frequentes até o pet se recuperar. Os registros de progresso mantêm o formato da série 0.9.


## Energia e gravação dos dados

- **Energia**. Toque em **Mesa** ou **Portátil** para alternar. Toque em **Hibernar** para escolher a duração. O modo anterior é preservado. Instalações novas começam em Mesa, com o painel disponível continuamente quando conectado.
- **Hibernar**. **Tempo** alterna entre 30, 60, 120, 240 ou 480 minutos. Segure **Desligar** por 3 segundos e solte para salvar e entrar em sono profundo. O despertar é pelo tempo escolhido, reset ou religamento. O toque não acorda o sono profundo. O firmware apaga o LED e a luz de fundo antes de hibernar. Alarmes nesse intervalo podem ser perdidos.
- **Desligar**. Na tela Hibernar, dê um toque curto em **Desligar**. Use **Cancelar** para voltar. Mantenha **Segure** pressionado por 3 segundos e solte para confirmar. Corte a energia somente ao ver **SALVO / Pode desligar**. O aparelho aguarda sem avançar o jogo. Use reset ou religue para voltar. Em caso de erro mantenha ligado e tente novamente. A placa não corta fisicamente a alimentação.

Os dois comandos gravam o pet, progresso, histórico e ajustes nos blocos alternados da 0.9.0, conferindo a leitura. A chave adicional resume1 guarda cronômetro, voltas, treino, séries, descanso, foco, pausa, temporizador e lembretes adiados. A retomada confere a integridade e as versões dos blocos. Contadores ativos continuam do ponto salvo. Tempo sem energia não conta. Partidas em curso, rascunhos, conexões e mensagens transitórias não fazem parte da retomada. O backup .arq mantém seu formato anterior e não inclui resume1. A gravação periódica continua a cada 10 minutos quando há alterações e em eventos importantes. Se houver queda antes da confirmação, ainda pode haver perda de alterações recentes.

## Ponte opcional para IA e status

No computador da mesma rede, inicie o Ollama com um modelo local já instalado. Use Python 3.10 ou mais recente. Substitua o IP e o nome do modelo no exemplo.

```
python Companion/arquedy.py 192.168.1.50 --modelo nome-do-modelo
```

Digite o código atual do painel no terminal e use Perguntar no Safari. A ponte consulta uma pergunta por vez e envia até 80 caracteres para o display. A pergunta fica em RAM por até dois minutos aguardando a ponte. Use Ctrl+C para encerrar. A ponte não inicia sozinha. Opcionalmente acrescente --status com a URL HTTPS de um endpoint seu que aceite HEAD para consultar o estado HTTP a cada cinco minutos. A ponte não instala serviços em VPS nem lê credenciais em servidores. Não foram implantadas integrações específicas com outros aplicativos.
