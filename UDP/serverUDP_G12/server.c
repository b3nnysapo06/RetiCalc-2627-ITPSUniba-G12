/*
 * Esonero Reti di Calcolatori a.a. 2026-27 - Assegnazione II: socket UDP e DNS
 * Gruppo: G12
 * Componenti: Benedetto Saponaro, Arcangelo Leone, Marco Vecchi
 * File: server.c
 *
 * Server UDP iterativo: riceve un messaggio iniziale dal client, risolve il
 * nome host con gethostbyaddr(), risponde "OK" e successivamente converte in
 * maiuscolo le vocali delle stringhe ricevute rinviandole al mittente.
 */

#if defined _WIN32
	#include <winsock2.h>
#else
	#define closesocket close
	#include <sys/socket.h>
	#include <arpa/inet.h>
	#include <netdb.h>
	#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define PROTOPORT 48000   // porta di default se non passata da riga di comando
#define BUFFERSIZE 512    // dimensione dei buffer di invio/ricezione

// Stampa un messaggio di errore
void ErrorHandler(char *errorMessage) {
	printf("%s", errorMessage);
}

// Libera Winsock (necessario solo su Windows)
void ClearWinSock() {
#if defined _WIN32
	WSACleanup();
#endif
}

int main(int argc, char *argv[]) {
	// Disattiva il buffer di stdout: output subito visibile nella console di Eclipse
	setvbuf(stdout, NULL, _IONBF, 0);

	// Porta: dal primo argomento se presente, altrimenti quella di default
	int port;
	if (argc > 1) {
		port = atoi(argv[1]);
	} else {
		port = PROTOPORT;
	}
	if (port < 0) {
		printf("bad port number %s \n", argv[1]);
		return 0;
	}

#if defined _WIN32
	// Inizializzazione di Winsock (versione 2.2)
	WSADATA wsaData;
	int iResult = WSAStartup(MAKEWORD(2,2), &wsaData);
	if (iResult != 0) {
		ErrorHandler("Error at WSAStartup()\n");
		return 0;
	}
#endif

	// CREAZIONE DELLA SOCKET
	int sock;
	sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (sock < 0) {
		ErrorHandler("socket creation failed.\n");
		ClearWinSock();
		return -1;
	}

	// COSTRUZIONE DELL'INDIRIZZO DEL SERVER
	struct sockaddr_in sad;
	memset(&sad, 0, sizeof(sad));
	sad.sin_family = AF_INET;
	sad.sin_addr.s_addr = inet_addr("127.0.0.1");
	sad.sin_port = htons(port);

	// BIND DELLA SOCKET
	if (bind(sock, (struct sockaddr*) &sad, sizeof(sad)) < 0) {
		ErrorHandler("bind failed.\n");
		closesocket(sock);
		ClearWinSock();
		return -1;
	}

	struct sockaddr_in cad;   // indirizzo del client
	int cadLen;
	char buf[BUFFERSIZE];
	int recvSize;
	printf("Server UDP in attesa sulla porta %d...\n", port);

	// Il server rimane sempre in ascolto di datagrammi
	while (1) {
		cadLen = sizeof(cad);
		recvSize = recvfrom(sock, buf, BUFFERSIZE - 1, 0, (struct sockaddr*) &cad, &cadLen);
		if (recvSize >= 0) {
			buf[recvSize] = '\0';   // recvfrom non aggiunge il terminatore

			if (strcmp(buf, "Ciao server") == 0) {
				// Risolve il nome host del client (DNS inverso)
				struct hostent *host;
				host = gethostbyaddr((char*) &cad.sin_addr, 4, AF_INET);
				if (host != NULL) {
					printf("%s ricevuto dal client con nomehost: %s\n", buf, host->h_name);
				} else {
					printf("%s ricevuto dal client con nomehost: %s\n", buf, inet_ntoa(cad.sin_addr));
				}

				// Invia "OK" al client
				char *ok = "OK";
				if (sendto(sock, ok, strlen(ok), 0, (struct sockaddr*) &cad, sizeof(cad)) != (int) strlen(ok)) {
					ErrorHandler("sendto() sent different number of bytes than expected\n");
				}
			} else {
				// Converte in MAIUSCOLO ogni vocale presente nella stringa ricevuta
				int i;
				for (i = 0; buf[i] != '\0'; i++) {
					char c = (char) tolower((unsigned char) buf[i]);
					if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') {
						buf[i] = (char) toupper((unsigned char) buf[i]);
					}
				}

				// Rinvia la stringa manipolata allo stesso client
				if (sendto(sock, buf, recvSize, 0, (struct sockaddr*) &cad, sizeof(cad)) != recvSize) {
					ErrorHandler("sendto() sent different number of bytes than expected\n");
				}
			}
		} else {
			ErrorHandler("recvfrom() failed\n");
		}
	}

	// Non raggiunto: il ciclo sopra e infinito
	closesocket(sock);
	ClearWinSock();
	return 0;
}
