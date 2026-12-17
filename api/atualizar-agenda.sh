#!/usr/bin/env bash
# Execute como o usuário que mantém a API. O sudo é usado apenas para Docker.
set -euo pipefail
umask 077
die(){ echo "$*" >&2; exit 1; }
version=eefbfc6070f73c3a7ec1d9e6d0e7892dc64c5973
repo=https://github.com/samuelenguni-beep/arquedy-mini-s3.git
for tool in sudo git python3 docker curl flock; do command -v "$tool" >/dev/null || die "Falta $tool"; done
exec 9>"$HOME/.arquedy-deploy.lock"
flock -n 9 || die "Outra atualização está rodando."
sudo docker compose version
docker_cmd(){ sudo docker "$@"; }
cid=$(docker_cmd ps --filter label=com.docker.compose.service=api --format '{{.ID}} {{.Ports}}' | awk '/127[.]0[.]0[.]1:18765->8080\/tcp/{print $1}')
[[ $cid =~ ^[0-9a-f]+$ ]] || die "Não encontrei uma única API Compose na porta 18765."
inspect(){ docker_cmd inspect --format "$1" "$cid"; }
project=$(inspect '{{ index .Config.Labels "com.docker.compose.project" }}')
old=$(inspect '{{ index .Config.Labels "com.docker.compose.project.working_dir" }}')
files=$(inspect '{{ index .Config.Labels "com.docker.compose.project.config_files" }}')
[[ "$files" == "$old/compose.yaml" && -r "$old/.env" && -r "$files" ]] || die "Configuração personalizada. Confira o Compose ativo em $old."
[[ $(docker_cmd port "$cid" 8080/tcp) == 127.0.0.1:18765 ]] || die "Mapeamento de porta diferente."
[[ $(inspect '{{.Config.Image}}') == "$project-api" || $(inspect '{{.Config.Image}}') == "$project-api:latest" ]] || die "Imagem personalizada. Confira o Compose antes de atualizar."
[[ $(docker_cmd image inspect "$project-api" --format '{{.Id}}') == "$(inspect '{{.Image}}')" ]] || die "A imagem em uso difere da tag de produção."
grep -Eq '^API_TOKEN=[[:alnum:]]{32,}$' "$old/.env" || die "Confira a entrada API_TOKEN no .env local."
base=http://127.0.0.1:18765
curl --max-time 6 -fsS "$base/health" >/dev/null
if curl --max-time 6 -fsS "$base/v1/agenda" >/dev/null 2>&1; then
  echo "Agenda já publicada. Nenhuma alteração."; exit 0
fi
target=$(mktemp -d "$HOME/arquedy-s3.XXXXXXXX")
echo "Preparando em $target/api. Instalação anterior preservada em $old."
git clone -q --single-branch -b s3-agenda-tela "$repo" "$target"
cd "$target"
git checkout -q --detach "$version"
cd api
python3 -m unittest discover
install -m 600 "$old/.env" .env
python3 - <<'PY'
from pathlib import Path
import re,secrets
p=Path('.env')
s=p.read_text()
keys=re.findall(r'(?m)^\s*(?:export\s+)?AGENDA_TOKEN[ \t]*=(.*)$',s)
if not keys or keys==['']:
    s=re.sub(r'(?m)^[ \t]*(?:export[ \t]+)?AGENDA_TOKEN[ \t]*=[ \t]*$','',s)
    s+='\nAGENDA_TOKEN='+secrets.token_hex(32)+'\n'
    p.write_text(s)
elif len(keys)!=1 or not re.fullmatch('[0-9a-fA-F]{64}',keys[0]):
    raise SystemExit('Revise AGENDA_TOKEN no arquivo local.')
if re.search(r'(?m)^API_TOKEN=(\w+)$',s)[1]==re.search(r'(?m)^\s*(?:export\s+)?AGENDA_TOKEN\s*=(\w+)$',s)[1]:
    raise SystemExit('A agenda requer chave independente.')
PY
compose(){ docker_cmd compose -p "$project" -f compose.yaml "$@"; }
compose config --quiet
docker_cmd inspect --format '{{range .Config.Env}}{{println .}}{{end}}' "$cid" | python3 -c '
import re,sys,hmac,pathlib
v=re.search(r"(?m)^API_TOKEN=(.+)$",pathlib.Path(".env").read_text())
current=re.search(r"(?m)^API_TOKEN=(.+)$",sys.stdin.read())
if not current or not v or not hmac.compare_digest(current[1],v[1]):
    raise SystemExit("O token do arquivo difere da API em execução. Nenhuma troca realizada.")'

# A imagem anterior permanece disponível para recuperação sem rede.
previous=$(inspect '{{.Image}}')
docker_cmd image tag "$previous" "$project-api:antes-agenda"
docker_cmd build -t "$project-api:agenda-$version" .
docker_cmd run --rm --network none --env-file .env -e AGENDA_DB=/data/test.sqlite "$project-api:agenda-$version" python -c '
import agenda,io,os,service,sources
from pathlib import Path
assert os.getuid()==10001 and os.getgid()==10001
for filename in ("agenda.py","agenda.html","service.py","sources.py","wsgi.py"):
    assert Path(filename).read_bytes()
assert len(agenda.TOKEN)>=32
env=dict(PATH_INFO="/v1/agenda/list",REQUEST_METHOD="POST",HTTP_AUTHORIZATION="Bearer "+agenda.TOKEN,CONTENT_LENGTH="2")
env["wsgi.input"]=io.BytesIO(b"{}")
status=[]
agenda.application(env,lambda code,h:status.append(code))
assert status==["200 OK"],status'
rollback(){
  trap - EXIT
  echo "Falha na troca. Recuperando a versão anterior." >&2
  docker_cmd image tag "$previous" "$project-api:latest"
  (cd "$old" && docker_cmd compose -p "$project" -f compose.yaml up -d --no-build --force-recreate api)
}
[[ "$(inspect '{{.Image}}')" == "$previous" ]] || die "O serviço mudou durante a preparação."
trap rollback EXIT
docker_cmd image tag "$project-api:agenda-$version" "$project-api:latest"
compose up -d --no-build --force-recreate api
for attempt in {1..30}; do
  if curl -fsS --max-time 4 "$base/health" >/dev/null 2>&1; then break; fi
  sleep 2
done
compose exec -T api python - <<'PY'
import json,os,urllib.request as u,urllib.error
def call(path,key=None,body=None):
    req=u.Request('http://127.0.0.1:8080'+path,data=body)
    if key:req.add_header('Authorization','Bearer '+os.environ[key])
    return u.urlopen(req,timeout=5).read()
def protected(path,body=None):
    try:call(path,None,body)
    except urllib.error.HTTPError as e:
        if e.code==401:return
        raise
    raise RuntimeError('Endpoint sem autenticação')
call('/v1/agenda')
protected('/v1/resumo')
protected('/v1/agenda/list',b'{}')
assert json.loads(call('/v1/resumo','API_TOKEN'))['v']==1
assert 'queue' in json.loads(call('/v1/agenda/list','AGENDA_TOKEN',b'{}'))
print('Resumo, agenda, SQLite e autenticação verificados.')
PY
curl -fsS --max-time 5 "$base/health"
trap - EXIT
echo
echo "API atualizada em $target/api. Chave da agenda no arquivo privado $target/api/.env."
echo "Não compartilhe esse arquivo. O túnel e a porta foram mantidos."
