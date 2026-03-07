#!/bin/bash

#set -e 

PROXYTEST="./socksprxy"
TOR_PORT=9050
TOR_HOST="127.0.0.1"
OUT=prxyotp.txt

echo "[*] Starting Tor..."
sudo systemctl start tor

echo "[*] Wasiting for Tor socks port...."
until nc -z $TOR_HOST $TOR_PORT; do 
	sleep 1
done

echo "[+] TOR is up" 


echo "[*] Testing Proxy list...."
"$PROXYTEST" | tee "$OUT"

BEST_SOCKS5=$(awk '$1=="socks5"{print $2 ":" $3, $4}' "$out" | sort -k2 -n | head -n1 | awk '{print $1}')

if [[ -n "$BEST_SOCKS5" ]]; then 
	echo "[+] Using SOCKS5 Proxy: $BEST_SOCKS5"
	export ALL_PROXY="socks5h://$BEST_SOCKS5"
	export http_proxy="$ALL_PROXY"
	export https_proxy="$ALL_PROXY"
else
	echo "[!] No Proxies Found -> Using Tor only"
	export ALL_PROXY="socks5h://127.0.0.1:9050"
	export http_proxy="$ALL_PROXY"
	export https_proxy="$ALL_PROXY"
fi


echo "[*] Verifying Route...."
curl --max-time 10 https://ifconfig.me || true

