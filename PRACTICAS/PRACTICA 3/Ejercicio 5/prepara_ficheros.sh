#!/bin/bash

# $# contiene el numero de argumentos recibidos; se comprueba que haya exactamente uno.
if [[ $# -ne 1 ]]; then
    # $0 contiene el nombre con el que se ha ejecutado el script.
    echo "Uso: $0 directorio"
    exit 1
fi

# $1 contiene el primer argumento recibido, que sera la ruta del directorio.
DIR="$1"

# La flag -d comprueba si la ruta existe y corresponde a un directorio.
if [[ -d "$DIR" ]]; then
    # $DIR contiene la ruta indicada; -r borra recursivamente y -f fuerza el borrado.
    rm -rf "$DIR"
fi

# $DIR indica donde crear el directorio; -p crea tambien las rutas intermedias.
mkdir -p "$DIR"  
# $DIR indica el directorio al que se cambia.
cd "$DIR"

mkdir   subdir
touch   fichero1
# La flag -n evita anadir un salto de linea, dejando exactamente 10 caracteres.
echo -n "0123456789" > fichero2
# La flag -s crea un enlace simbolico: apunta desde enlaceS hacia fichero2.
ln -s   fichero2 enlaceS
ln      fichero2 enlaceH

# Se recorre cada elemento creado y stat muestra sus atributos.
for fichero in subdir fichero1 fichero2 enlaceS enlaceH; do
    # $fichero contiene el nombre del elemento actual.
    stat "$fichero"
done

# Comentarios:
#
# - $# cuenta argumentos y $0/$1 contienen el nombre del script y su primer argumento. [[ ... ]] evalúa
#   condiciones Bash; exit 1 finaliza con estado de error.
#
# - -d comprueba que la ruta exista como directorio. rm -rf borra recursivamente y sin pedir confirmación, por
#   lo que la variable se protege con comillas para tratarla como una única ruta. El estado de rm no se
#   comprueba en este script.
#
# - mkdir -p crea directorios intermedios sin fallar si ya existen; cd cambia el directorio de trabajo del
#   proceso shell y puede fallar si la ruta no es accesible.
#
# - mkdir crea un subdirectorio, touch crea un archivo vacío o actualiza su fecha, y la redirección >
#   crea/trunca fichero2 antes de escribir en él. echo -n omite el salto final.
#
# - ln -s crea un enlace simbólico y ln sin -s crea un enlace duro; ambos devuelven estado distinto de cero
#   ante errores (por ejemplo, destino existente), no comprobado aquí.
#
# - for recorre los cinco nombres; stat muestra sus metadatos y devuelve error si no puede inspeccionar
#   alguno. La ruta dada al script se usa para reconstruir el directorio.
