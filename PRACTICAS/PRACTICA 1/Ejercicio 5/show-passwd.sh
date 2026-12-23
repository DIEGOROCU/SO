#!/bin/bash

# $1 es el primer argumento posicional. ${1:-/etc/passwd} asigna /etc/passwd si $1 está vacío.
FILE=${1:-/etc/passwd}
entry_number=0

# IFS=':' altera el "Internal Field Separator" solo para este read. 'read -r' previene escapar barras invertidas.
while IFS=':' read -r login_name encrypted_pass uid gid user_name user_home user_shell
do
    # Comprueba si variable está vacía (-z) o es un comentario que empieza por '#' (usando match/strip paramétrico)
    if [ -z "$login_name" ] || [ "${login_name#\#}" != "$login_name" ]; then
        continue # Ignorar línea y pasar a la siguiente
    fi

    # dirname extrae la ruta al directorio superior. $() ejecuta comandos y captura la salida
    if [ "$(dirname "$user_home")" = "/home" ]; then
        # printf ofrece un string format %s tipo C en lugar de echo, es más seguro y fácil de predecir
        printf '[Entry #%d]\n\tlogin=%s\n\tenc_pass=%s\n\tuid=%s\n\tgid=%s\n\tuser_name=%s\n\thome=%s\n\tshell=%s\n' \
            "$entry_number" "$login_name" "$encrypted_pass" "$uid" "$gid" \
            "$user_name" "$user_home" "$user_shell"
        
        # $(( ... )) es un bloque de evaluación aritmética en Bash
        entry_number=$((entry_number + 1))
    fi
# < manda el archivo FILE como Standard Input al bucle while completo
done < "$FILE"

# Comentarios:
#
# - ${1:-/etc/passwd} usa el primer argumento si está definido y no vacío; si no, toma /etc/passwd. "$FILE"
#   entre comillas conserva espacios y caracteres especiales.
#
# - read -r lee una línea en las variables indicadas; -r evita interpretar '\' como escape. IFS=':' define ':'
#   como separador de campos solo para esta lectura.
#
# - La redirección done < "$FILE" alimenta el bucle con el archivo sin crear un subshell adicional para el
#   while. Si el archivo no existe o no puede leerse, Bash informa del error de redirección, aunque el script
#   no comprueba explícitamente el estado.
#
# - ${login_name#\#} elimina el prefijo '#' más corto si existe; compararlo con el valor original permite
#   descartar líneas de comentario. -z comprueba si la cadena está vacía.
#
# - dirname "$user_home" imprime el directorio padre de la ruta y $() captura esa salida; el comando devuelve
#   un estado distinto de cero si no puede procesar la entrada.
#
# - printf interpreta el formato y escribe los campos en stdout; devuelve un estado de éxito/error, no
#   comprobado aquí. $((entry_number + 1)) evalúa aritmética entera Bash.
