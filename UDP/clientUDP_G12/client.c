/*
 * Esonero Reti di Calcolatori a.a. 2026-27 - Assegnazione II: socket UDP e DNS
 * Gruppo: G12
 * Componenti: Benedetto Saponaro, Arcangelo Leone, Marco Vecchi
 * File: client.c
 *
 * Client UDP: risolve il nome host del server tramite gethostbyname(), invia un
 * messaggio iniziale, riceve "OK", poi invia stringhe alfanumeriche e stampa
 * le vocali maiuscole ricevute fino all'inserimento della stringa vuota.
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

#define BUFFERSIZE 512   // dimensione dei buffer di invio/ricezione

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

// Verifica che la stringa contenga solo caratteri alfanumerici
int isAlfanumerica(const char *str) {
	int valida = 1;
	int i = 0;
	while (str[i] != '\0' && valida) {
		if (!isalnum((unsigned char) str[i])) {
			valida = 0;
		}
		i++;
	}
	return valida;
}

int main(void) {
	// Disattiva il buffer di stdout: output subito visibile nella console di Eclipse
	setvbuf(stdout, NULL, _IONBF, 0);

#if defined _WIN32
	// Inizializzazione di Winsock (versione 2.2)
	WSADATA wsaData;
	int iResult = WSAStartup(MAKEWORD(2,2), &wsaData);
	if (iResult != 0) {
		printf("error at WSAStartup\n");
		return -1;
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

	// Legge da tastiera nome host e porta del server
	char nomeHost[64];
	int porta;
	printf("Inserisci il nome dell'host del server: ");
	scanf("%63s", nomeHost);
	printf("Inserisci la porta del server: ");
	scanf("%d", &porta);

	// Risolve il nome host in indirizzo IP tramite gethostbyname()
	struct hostent *host;
	host = gethostbyname(nomeHost);
	if (host == NULL) {
		ErrorHandler("gethostbyname() failed.\n");
		closesocket(sock);
		ClearWinSock();
		return -1;
	}

	// COSTRUZIONE DELL'INDIRIZZO DEL SERVER (il client non effettua bind)
	struct sockaddr_in sad;
	memset(&sad, 0, sizeof(sad));
	sad.sin_family = AF_INET;
	sad.sin_port = htons(porta);
	memcpy(&sad.sin_addr, host->h_addr_list[0], host->h_length);

	// INVIO DEL MESSAGGIO INIZIALE AL SERVER
	char *msgIniziale = "Ciao server";
	if (sendto(sock, msgIniziale, strlen(msgIniziale), 0, (struct sockaddr*) &sad, sizeof(sad)) != (int) strlen(msgIniziale)) {
		ErrorHandler("sendto() sent different number of bytes than expected\n");
		closesocket(sock);
		ClearWinSock();
		return -1;
	}

	// RICEZIONE E STAMPA DI "OK"
	char buf[BUFFERSIZE];
	struct sockaddr_in fromAddr;
	int fromLen = sizeof(fromAddr);
	int recvSize = recvfrom(sock, buf, BUFFERSIZE - 1, 0, (struct sockaddr*) &fromAddr, &fromLen);
	if (recvSize < 0) {
		ErrorHandler("recvfrom() failed\n");
		closesocket(sock);
		ClearWinSock();
		return -1;
	}
	if (sad.sin_addr.s_addr != fromAddr.sin_addr.s_addr) {
		ErrorHandler("Error: received a packet from unknown source.\n");
		closesocket(sock);
		ClearWinSock();
		return -1;
	}
	buf[recvSize] = '\0';
	printf("%s\n", buf);

	// Svuota il '\n' rimasto nel buffer di input dopo gli scanf
	int c;
	while ((c = getchar()) != '\n' && c != EOF);

	// Si ripete finche l'utente non inserisce la stringa vuota
	char stringa[BUFFERSIZE];
	int continua = 1;
	while (continua) {
		printf("Inserisci una stringa alfanumerica (invio vuoto per uscire): ");
		if (fgets(stringa, BUFFERSIZE, stdin) == NULL) {
			stringa[0] = '\0';
		}
		stringa[strcspn(stringa, "\n")] = '\0';   // rimuove il '\n' finale

		if (strlen(stringa) == 0) {
			continua = 0;   // stringa vuota: il client termina
		} else if (!isAlfanumerica(stringa)) {
			printf("Errore: inserisci solo caratteri alfanumerici (senza spazi o simboli).\n");
		} else {
			// Invia la stringa al server
			int lenStr = strlen(stringa);
			if (sendto(sock, stringa, lenStr, 0, (struct sockaddr*) &sad, sizeof(sad)) != lenStr) {
				ErrorHandler("sendto() sent different number of bytes than expected\n");
				continua = 0;
			} else {
				// Riceve la stringa manipolata dal server
				fromLen = sizeof(fromAddr);
				recvSize = recvfrom(sock, buf, BUFFERSIZE - 1, 0, (struct sockaddr*) &fromAddr, &fromLen);
				if (recvSize < 0) {
					ErrorHandler("recvfrom() failed\n");
					continua = 0;
				} else if (sad.sin_addr.s_addr != fromAddr.sin_addr.s_addr) {
					ErrorHandler("Error: received a packet from unknown source.\n");
					continua = 0;
				} else {
					buf[recvSize] = '\0';

					// Visualizza sullo std output ogni vocale maiuscola ricevuta
					int i;
					for (i = 0; buf[i] != '\0'; i++) {
						if (buf[i] == 'A' || buf[i] == 'E' || buf[i] == 'I' || buf[i] == 'O' || buf[i] == 'U') {
							printf("%c", buf[i]);
						}
					}
					printf("\n");
				}
			}
		}
	}

	// Chiude la socket e termina
	closesocket(sock);
	ClearWinSock();
	return 0;
}
