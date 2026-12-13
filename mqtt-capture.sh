#!/usr/bin/env bash
# Captura o tráfego MQTT no (broker) e mostra-o em direto no Wireshark.
# Uso:   ./mqtt-capture.sh [IP_DO_PI] [INTERFACE]
# Ex.:   ./mqtt-capture.sh                      # valores default
#        ./mqtt-capture.sh 192.168.236.50       # IP diferente
# Vars opcionais: PI_USER, MQTT_PORT [default 1883]
#
# Requisitos: chave SSH já copiada para o Pi, tcpdump no Pi
# utilizador no grupo "wireshark" no portátil.

set -uo pipefail

PI_HOST="${1:-192.168.236.169}"
IFACE="${2:-wlan0}"
PI_USER="${PI_USER:-leonel}"
PORT="${MQTT_PORT:-1883}"
TARGET="${PI_USER}@${PI_HOST}"

# Se a sessão ainda não tem o grupo "wireshark", reabre o script com esse grupo
# evita ter de terminar a sessão. Precisa do comando 'sg' (util-linux-extra)
if ! id -nG | tr ' ' '\n' | grep -qx wireshark; then
    if [ -z "${MQTTCAP_SG:-}" ] && command -v sg >/dev/null 2>&1 \
        && getent group wireshark | grep -qw "${USER}"; then
        export MQTTCAP_SG=1
        exec sg wireshark -c "$(printf '%q ' "$0" "$@")"
    fi
    echo "Aviso: a sessão não tem o grupo 'wireshark'; o Wireshark pode falhar com 'dumpcap: Permissão recusada'." >&2
    echo -e "\tTermina a sessão e volta a entrar, ou instala: sudo apt install util-linux-extra" >&2
fi

# Sem passwor. se a chave SSH não estiver configurada falha logo em vez de ficar à espera
SSH_OPTS=(-o BatchMode=yes -o ConnectTimeout=5)

# Um SSH sem terminal não inclui /usr/sbin no PATH, e o tcpdump pode estar lá.
# Por isso o PATH é completado em todos os comandos remotos.
REMOTE_PATH='export PATH="$PATH:/usr/sbin:/sbin"'

# Verifica, num só SSH, a ligação e se o Pi deixa capturar sem password:
# - sudo sem password, ou
# - tcpdump com capabilities (setcap)
# Códigos de saída: 0 = pronto, 127 = tcpdump não existe, 255 = SSH falhou,
# 1 = falta a permissão de captura.
CHECK_CMD="${REMOTE_PATH}; "'command -v tcpdump >/dev/null || exit 127
sudo -n true 2>/dev/null || getcap "$(readlink -f "$(command -v tcpdump)")" 2>/dev/null | grep -q cap_net_raw'

check_pi() {
    ssh "${SSH_OPTS[@]}" "${TARGET}" "${CHECK_CMD}"
    rc=$?
}

echo "A verificar ${TARGET}..."
check_pi

if [ "$rc" -eq 255 ]; then
    echo "Erro: não consigo entrar por SSH em ${TARGET} sem password." >&2
    echo -e "\tConfirma o IP (no Pi: hostname -I), o hotspot, e a chave (ssh-copy-id)." >&2
    exit 1
elif [ "$rc" -eq 127 ]; then
    echo "Erro: o tcpdump não está instalado no Pi (sudo apt install tcpdump)." >&2
    exit 1
elif [ "$rc" -ne 0 ]; then
    # Corrige sozinho: pede a password sudo do Pi, só quando falta a permissão.
    echo "O tcpdump no Pi ainda não tem permissão para capturar. A configurar..."
    echo "(vai pedir a password sudo do Pi; só acontece quando a permissão se perde,"
    echo " por exemplo depois de atualizar o tcpdump)"
    ssh -t -o ConnectTimeout=5 "${TARGET}" \
        "${REMOTE_PATH}; sudo setcap cap_net_raw,cap_net_admin=eip \"\$(readlink -f \"\$(command -v tcpdump)\")\""
    check_pi
    if [ "$rc" -ne 0 ]; then
        echo "Erro: continua sem permissão para capturar no Pi." >&2
        echo "      No Pi, vê: getcap \$(readlink -f \$(command -v tcpdump))" >&2
        exit 1
    fi
fi

echo "A capturar porta ${PORT} em ${IFACE}. Fecha o Wireshark para parar."
ssh "${SSH_OPTS[@]}" "${TARGET}" \
    "${REMOTE_PATH}; if sudo -n true 2>/dev/null; then sudo tcpdump -i ${IFACE} -U -s0 -w - 'port ${PORT}'; else tcpdump -i ${IFACE} -U -s0 -w - 'port ${PORT}'; fi" \
    | wireshark -k -i -
