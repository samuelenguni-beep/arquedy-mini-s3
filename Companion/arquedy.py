"""Ponte opcional do pet para Ollama local e um endereço de status HTTPS."""
import argparse
import getpass
import ipaddress
import json
import time
import unicodedata
import urllib.request as url
import urllib.parse as parse

class NoRedirect(url.HTTPRedirectHandler):
    def redirect_request(self, *args, **kwargs):
        return None

http=url.build_opener(url.ProxyHandler({}), NoRedirect())

def display(text):
    return " ".join(unicodedata.normalize("NFKD",text).encode("ascii","ignore").decode().split())[:80]

def local(ip):
    host=ipaddress.IPv4Address(ip)
    if not any(host in ipaddress.ip_network(net) for net in ("192.168.0.0/16","10.0.0.0/8","172.16.0.0/12")):
        raise ValueError("Use o IPv4 privado que aparece em Painel.")
    return "http://"+str(host)

def pet(base,key,route,**data):
    body=parse.urlencode(data).encode()
    req=url.Request(base+"/"+route,body,headers={"X-Arq":key})
    with http.open(req,timeout=5) as r:
        return r.read(65536).decode()

def ask(model,q):
    payload={"model":model,"stream":False,"system":"Você é Arquedy, pet de mesa afetuoso e irônico. Responda em português em uma frase curta com até 75 caracteres.","prompt":q,"options":{"num_predict":72}}
    req=url.Request("http://127.0.0.1:11434/api/generate",json.dumps(payload).encode(),headers={"Content-Type":"application/json"})
    with http.open(req,timeout=120) as r:
        return display(json.load(r)["response"]) or "Sem resposta do modelo."

def status(endpoint):
    parts=parse.urlsplit(endpoint)
    if parts.scheme!="https" or not parts.hostname or parts.username or parts.password:
        raise ValueError("Use um endpoint HTTPS de status sem credenciais.")
    with http.open(url.Request(endpoint,method="HEAD"),timeout=8) as r:
        return "Servico HTTP "+str(r.status)

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("ip")
    ap.add_argument("--modelo",required=True,help="Nome de um modelo já instalado no Ollama")
    ap.add_argument("--status",help="Endpoint HTTPS próprio opcional, consultado a cada cinco minutos")
    a=ap.parse_args()
    base=local(a.ip)
    key=getpass.getpass("Código exibido em Painel: ")
    pet(base,key,"state")
    print("Pronto. Use Perguntar no painel. Ctrl+C encerra.")
    last=0
    previous=None
    while True:
        q=pet(base,key,"question")
        if q:
            try: reply=ask(a.modelo,q)
            except Exception: reply="Ollama indisponivel. Confira o modelo."
            pet(base,key,"msg",text=reply)
        if a.status and time.monotonic()-last>=300:
            last=time.monotonic()
            try: result=status(a.status)
            except Exception: result="Nao consegui consultar o servico."
            if result!=previous: pet(base,key,"msg",text=result)
            previous=result
        time.sleep(3)

if __name__=="__main__":
    try:main()
    except KeyboardInterrupt:pass
    except Exception as e:raise SystemExit("Confira rede, código e parâmetros. "+str(e))

