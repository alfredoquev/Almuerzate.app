# ---------- Stage 1: compile main.so on Linux ----------
FROM debian:bookworm-slim AS cpp-builder
RUN apt-get update \
 && apt-get install -y --no-install-recommends g++ \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY Backend/Business/main.cpp Backend/Business/clases.hpp Backend/Business/clases_sesion.hpp ./
RUN g++ -std=c++17 -O2 -fPIC -shared -o main.so main.cpp

# ---------- Stage 2: PHP + PostgreSQL + FFI ----------
FROM php:8.3-apache-bookworm
RUN apt-get update \
 && apt-get install -y --no-install-recommends libpq-dev libffi-dev \
 && docker-php-ext-configure ffi --with-ffi \
 && docker-php-ext-install pdo_pgsql pgsql ffi \
 && apt-get purge -y --auto-remove libffi-dev \
 && rm -rf /var/lib/apt/lists/*
RUN echo 'ffi.enable=true' > /usr/local/etc/php/conf.d/zz-ffi.ini

# Site root = Frontend/  ->  http://IP:6767/ opens index.html
ENV APACHE_DOCUMENT_ROOT=/var/www/html/Frontend
RUN sed -ri -e 's!/var/www/html!${APACHE_DOCUMENT_ROOT}!g' /etc/apache2/sites-available/*.conf \
 && sed -ri -e 's!/var/www/!${APACHE_DOCUMENT_ROOT}!g' /etc/apache2/apache2.conf /etc/apache2/conf-available/*.conf

# No folder listings; block downloads of sensitive files (.sql included)
RUN printf '%s\n' \
  '<Directory /var/www/html>' \
  '    Options -Indexes' \
  '</Directory>' \
  '<FilesMatch "\.(cpp|hpp|h|so|dll|sql|yml|yaml|env|tar)$|^Dockerfile">' \
  '    Require all denied' \
  '</FilesMatch>' \
  > /etc/apache2/conf-available/hardening.conf \
 && a2enconf hardening

COPY . /var/www/html/
COPY --from=cpp-builder /src/main.so /var/www/html/Backend/Business/main.so
