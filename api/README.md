# API do Arquedy Mini

[Agenda remota do S3 — configuração e sincronização](AGENDA.md)

A VPS consulta Open-Meteo, ESPN e g1 em segundo plano. O ESP32-S3 recebe até 14 cartões em uma única consulta HTTPS. O relógio continua usando o NTP do firmware. O campo `ts` serve para diagnóstico.

Se a API já atende outro Arquedy Mini, use a mesma URL e o token local no S3. Uma segunda instalação na VPS é desnecessária.

## Ubuntu com Docker Compose

No terminal da VPS, confira a instalação e a disponibilidade da porta. Se algum comando do Docker falhar, confira a [instalação no Ubuntu](https://docs.docker.com/engine/install/ubuntu/) antes de prosseguir. Se a porta já estiver ocupada, altere 18765 no Compose e no proxy.

```bash
docker --version
docker compose version
sudo docker info >/dev/null
ss -ltn 'sport = :18765'
```

Para uma primeira instalação em uma pasta nova, use a branch main. Não substitua um arquivo de configuração existente.

```bash
git clone --single-branch --branch main https://github.com/samuelenguni-beep/arquedy-mini-s3.git arquedy-vps
cd arquedy-vps/api
umask 077
cp .env.example .env
printf 'API_TOKEN=%s\n' "$(openssl rand -hex 24)" >> .env
grep -Eq '^API_TOKEN=[0-9a-f]{48}$' .env && sudo docker compose up -d --build
sudo docker compose ps
curl -i http://127.0.0.1:18765/health
```

Aguarde as primeiras consultas. Enquanto todas estiverem indisponíveis, a resposta é HTTP 503. Com as quatro fontes disponíveis, o resultado esperado é

```json
{"weather":"ok","next":"ok","results":"ok","news":"ok"}
```

Para testar o resumo sem salvar o token no histórico, execute dentro de `api/`

```bash
token=$(sed -n 's/^API_TOKEN=//p' .env)
printf 'Authorization: Bearer %s\n' "$token" | curl -fsS -H @- http://127.0.0.1:18765/v1/resumo | python3 -m json.tool
unset token
```

Para ver falhas, use `sudo docker compose logs --tail 40 api`. Para parar apenas este projeto, use `sudo docker compose down`. Para atualizar, use `git pull --ff-only` e repita `sudo docker compose up -d --build`. O cache fica em memória e é reconstruído após reiniciar. Mantenha um único worker sem preload.

## HTTPS e placa

O Compose publica a API em `127.0.0.1:18765`. Escolha uma das opções abaixo. Nos exemplos, substitua `api.exemplo.com` pelo domínio da instalação.

### Cloudflare Tunnel

Esta foi a configuração usada no teste confirmado em 14/12/2026. O serviço `cloudflared` roda no Ubuntu, com o túnel gerenciado localmente. O ESP32 usa HTTPS até a Cloudflare. O conector acessa a API por HTTP no próprio host. Mantenha a porta 18765 restrita à VPS.

1. Confirme que a consulta local em `/health` funciona. Salve uma cópia do arquivo ativo do túnel fora do repositório.
2. Adicione o bloco abaixo à lista `ingress` existente, antes de qualquer regra abrangente que aceite esse domínio. Preserve as demais rotas e deixe a regra geral por último.

```yaml
  - hostname: api.exemplo.com
    service: http://127.0.0.1:18765
```

3. Valide o arquivo e confirme que o teste da URL seleciona a porta 18765. Ajuste o caminho se o serviço usar outro arquivo.

```bash
sudo cloudflared tunnel --config /etc/cloudflared/config.yml ingress validate
sudo cloudflared tunnel --config /etc/cloudflared/config.yml ingress rule https://api.exemplo.com/v1/resumo
```

4. No DNS da zona, crie um CNAME com proxy ativado para o subdomínio escolhido, apontando para `<UUID-do-tunel>.cfargotunnel.com`. Substitua o identificador localmente. O painel DNS permite criar esse registro mesmo quando o comando de DNS da VPS não encontra `cert.pem`.
5. Após validar, reinicie o serviço em uma janela adequada. Com uma única réplica, as outras aplicações do túnel podem ficar brevemente indisponíveis.

```bash
sudo systemctl restart cloudflared
sudo systemctl is-active cloudflared
```

Se o túnel deixar de funcionar, restaure a cópia anterior, valide e reinicie o serviço. Não publique o arquivo do túnel, certificados ou credenciais. Consulte a [documentação das regras locais](https://developers.cloudflare.com/tunnel/features/locally-managed-tunnels/configuration-file/).

### Proxy reverso convencional

Se já utiliza Caddy no próprio Ubuntu, acrescente ao arquivo existente um bloco como este, substituindo o domínio

```caddyfile
api.exemplo.com {
    reverse_proxy 127.0.0.1:18765
}
```

Se usa Nginx ou um painel no host, encaminhe o subdomínio para `http://127.0.0.1:18765` preservando o cabeçalho Authorization. Em um proxy dentro de outro contêiner, o endereço local aponta para o próprio contêiner. Nesse caso configure uma rede Docker compartilhada e use o serviço `api:8080`. Não instale outro proxy nas mesmas portas. Teste `https://api.exemplo.com/health` e repita o teste do resumo com a URL HTTPS real.

### Teste externo

Na pasta `api/` da VPS, ajuste o domínio e confira a resposta pública e o resumo autenticado. O teste lê o token localmente e imprime apenas o estado das fontes e as contagens de cartões.

```bash
base=https://api.exemplo.com
curl -fsS "$base/health" | python3 -m json.tool
token=$(sed -n 's/^API_TOKEN=//p' .env)
printf 'Authorization: Bearer %s\n' "$token" | curl -fsS -H @- "$base/v1/resumo" |
  python3 -c 'import json,sys
d=json.load(sys.stdin)
assert d["v"] == 1
for k in ("weather","next","results","news"):
    print(k, len(d[k]["cards"]) if d[k] else "indisponível")'
unset token
```

### Firmware

Adicione apenas as duas linhas abaixo ao seu `ArquedyMini/Private.h` local, preservando suas configurações. Substitua os exemplos pela URL real e pelo valor de API_TOKEN gerado na VPS. Nunca publique esse arquivo, o .env, o token ou o binário personalizado.

```cpp
#define ARQ_API_URL "https://api.exemplo.com/v1/resumo"
#define ARQ_API_TOKEN "substitua-pelo-token-da-vps"
```

Grave o firmware da mesma branch, aguarde a sincronização da hora e teste Clima, Futebol e Notícias. O comando **Atualizar** consulta o cache da VPS. O ESP consulta automaticamente a cada 15 minutos quando disponível e tenta de novo após 5 minutos em caso de falha. O código mantém a validação TLS. Se aparecer “Negociacao TLS”, anote o valor e a RAM pré-TLS. A resposta menor só ajuda depois de estabelecer HTTPS. Para voltar às consultas diretas, retire as duas linhas e recompile.

## Diagnóstico

O título **Clima / API** confirma que o firmware foi compilado com a URL da VPS. O título aparece mesmo sem uma resposta válida. A tela inicial mantém os traços enquanto o clima estiver indisponível ou vencido. O comando **Atualizar** em Clima solicita o resumo completo.

| Mensagem | O que conferir |
|---|---|
| Falta token API | Defina ARQ_API_TOKEN no Private.h local e grave novamente. |
| Token recusado, 401 | Confira a chave usada pelo serviço e a da placa. Cole apenas o valor, sem o prefixo Bearer. |
| Acesso negado, 403 | Confira as regras do proxy para o endereço da API. |
| API sem dados, 503 | Confira /health e aguarde as consultas iniciais. |
| Fonte ausente | Consulte /health para identificar a fonte afetada. |
| Erro X509, 12288 | A validação do certificado falhou antes de receber HTTP. Confira hora, domínio, cadeia de certificados e versão do núcleo ESP32. |
| Formato API | Confira se a URL termina em /v1/resumo e devolve JSON v1. A rota /health serve apenas para diagnóstico. |

Não inclua tokens em prints, logs ou commits. Uma resposta saudável em /health ainda exige verificar a consulta autenticada e o HTTPS na placa.

## Contrato e validade

`GET /v1/resumo` retorna JSON v1 com até 3072 bytes. A cidade e as coordenadas são definidas na VPS. O padrão é Monte Mor, SP, com coordenadas aproximadas. Cada fonte contém `cards` com pares de título e detalhe em ASCII, `age` em segundos desde a última consulta bem-sucedida e `stale` para sinalizar falha ou atraso. A idade mede a consulta, não a publicação original. O clima inclui `rain`. As partidas são do São Paulo FC e os horários usam UTC−3.

| Campo | Atualização na VPS | Expira em | Cartões |
|---|---|---|---|
| weather | 15 min | 30 min | atual e +1, +3, +5 h |
| next | 6 h | 12 h | até 3 jogos futuros na consulta |
| results | 1 h | 2 h | até 3 resultados |
| news | 30 min | 1 h | até 4 notícias |

Cada fonte com falha tenta novamente após 5 minutos. Uma fonte vencida ou sem resposta válida aparece como `null`. Uma lista de jogos vazia indica consulta válida sem partidas. `GET /health` é público e informa apenas o estado das fontes. O resumo exige Bearer. O servidor exige API_TOKEN com pelo menos 32 letras ou números ASCII para iniciar. Os dados vêm de serviços externos que podem mudar de formato ou ficar indisponíveis.

## Testes no PC

Em `api/`, execute `python3 -m unittest` com Python 3.11 ou mais recente. Para testar o leitor C++ com o serviço local em execução, instale g++ e libcjson-dev no Ubuntu e execute

```bash
g++ -std=c++17 -I/usr/include/cjson ../TestesPC/summary.cpp -lcjson -o /tmp/arquedy-reader
token=$(sed -n 's/^API_TOKEN=//p' .env)
printf 'Authorization: Bearer %s\n' "$token" | curl -fsS -H @- http://127.0.0.1:18765/v1/resumo | /tmp/arquedy-reader
unset token
```

O último teste pressupõe as quatro fontes disponíveis e também verifica rejeição de cartões inválidos, falha parcial e supressão do alerta de chuva com dados antigos.
