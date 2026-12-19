import vida
from service import TOKEN, application, cache

if len(TOKEN) < 32 or not TOKEN.isascii() or not TOKEN.isalnum():
    raise RuntimeError("Configure API_TOKEN com ao menos 32 letras ou numeros ASCII")

cache.start()
vida.start()
