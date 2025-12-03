#!/bin/bash
# tests/run_tests.sh
# Script básico para lanzar servidores en background y hacer pruebas con nc
# Requiere: nc (netcat), timeout

set -e

# Puertos a probar
PORTS=(9000 9001 9002)
SERVER_BIN=../server
LOGFILE=results.log

echo "Iniciando pruebas..." > $LOGFILE

# Compila
echo "Compilando..." | tee -a $LOGFILE
make

# Iniciar servidor en background
echo "Lanzando servidor en puertos: ${PORTS[*]}" | tee -a $LOGFILE
$SERVER_BIN ${PORTS[*]} &
SERVER_PID=$!
sleep 1

echo "PID del servidor: $SERVER_PID" | tee -a $LOGFILE

# Prueba básica echo
for p in "${PORTS[@]}"; do
  echo -n "Probando puerto $p ... " | tee -a $LOGFILE
  # enviar comando y leer salida (timeout 2s)
  echo "echo prueba desde puerto $p" | timeout 2 nc -N localhost $p > tmp.out 2>/dev/null || true
  if grep -q "prueba desde puerto" tmp.out; then
    echo "OK" | tee -a $LOGFILE
  else
    echo "FALLO" | tee -a $LOGFILE
    echo "Salida:" >> $LOGFILE
    cat tmp.out >> $LOGFILE
  fi
done

# Prueba comando prohibido
echo "rm -rf /" | timeout 2 nc -N localhost ${PORTS[0]} > tmp.out 2>/dev/null || true
if grep -q "ERROR: Comando bloqueado" tmp.out; then
  echo "Comando prohibido: OK" | tee -a $LOGFILE
else
  echo "Comando prohibido: FALLO" | tee -a $LOGFILE
  cat tmp.out >> $LOGFILE
fi

# Finalizar servidor
kill $SERVER_PID 2>/dev/null || true
wait $SERVER_PID 2>/dev/null || true

echo "Pruebas finalizadas. Revisa $LOGFILE para detalles."
