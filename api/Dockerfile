FROM python:3.12-slim
WORKDIR /app
ENV PYTHONDONTWRITEBYTECODE=1 PYTHONUNBUFFERED=1
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt
RUN mkdir -p /data && chown 10001:10001 /data
COPY vida.py agenda.py agenda.html sources.py service.py wsgi.py ./
# A private checkout (umask 077) can leave root-owned source files at 0600.
# Give the runtime group read access only to the application and its form.
RUN chgrp 10001 vida.py agenda.py agenda.html sources.py service.py wsgi.py && \
    chmod 0440 vida.py agenda.py agenda.html sources.py service.py wsgi.py
USER 10001:10001
CMD ["gunicorn", "--no-control-socket", "--bind", "0.0.0.0:8080", "--workers", "1", "--threads", "4", "wsgi:application"]
