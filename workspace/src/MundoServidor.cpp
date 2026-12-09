#include <fstream>
#include <iostream>
#include "MundoServidor.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

using namespace std;

CMundo::CMundo()
{
	Init();
}

CMundo::~CMundo()
{
	close(fd_FIFO);
	close(fd_FIFO_cliente);
	close(fd_FIFO_teclas);
}

void CMundo::InitGL()
{
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	
	glMatrixMode(GL_PROJECTION);
	gluPerspective(40.0, 800/600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable(GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT));

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r,g,b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);
	int len = strlen(mensaje);
	for (int i = 0; i < len; i++) 
		glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, mensaje[i]);
		
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable(GL_DEPTH_TEST);
}

void CMundo::OnDraw()
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,
		0.0, 0.0, 0.0,
		0.0, 1.0, 0.0);

	char cad[100];
	sprintf(cad, "Jugador1: %d", puntos1);
	print(cad, 10, 0, 1, 1, 1);
	sprintf(cad, "Jugador2: %d", puntos2);
	print(cad, 650, 0, 1, 1, 1);

	for(int i = 0; i < paredes.size(); i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();

	glutSwapBuffers();
}

void CMundo::OnTimer(int value)
{
	jugador1.Mueve(0.025f);
	jugador2.Mueve(0.025f);
	esfera.Mueve(0.025f);

	typedef struct puntuacion {
		int jugador;
		int puntos;
	};
	puntuacion p;

	for(int i = 0; i < paredes.size(); i++)
	{
		paredes[i].Rebota(esfera);
		paredes[i].Rebota(jugador1);
		paredes[i].Rebota(jugador2);
	}

	jugador1.Rebota(esfera);
	jugador2.Rebota(esfera);

	if(fondo_izq.Rebota(esfera))
	{
		esfera.centro.x = 0;
		esfera.centro.y = rand() / (float)RAND_MAX;
		esfera.velocidad.x = 2 + 2 * rand() / (float)RAND_MAX;
		esfera.velocidad.y = 2 + 2 * rand() / (float)RAND_MAX;
		puntos2++;
		p.jugador = 2;
		p.puntos = puntos2;
		write(fd_FIFO, &p, sizeof(puntuacion));
	}

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x = 0;
		esfera.centro.y = rand() / (float)RAND_MAX;
		esfera.velocidad.x = -2 - 2 * rand() / (float)RAND_MAX;
		esfera.velocidad.y = -2 - 2 * rand() / (float)RAND_MAX;
		puntos1++;
		p.jugador = 1;
		p.puntos = puntos1;
		write(fd_FIFO, &p, sizeof(puntuacion));
	}

	if (puntos1 == 3 || puntos2 == 3)
	{
		exit(0);
	}

	// Enviar estado actual del juego al cliente (13 valores incluyendo el radio)
	sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %f %d %d",
		esfera.radio,
		esfera.centro.x, esfera.centro.y,
		jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
		jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
		puntos1, puntos2);
	write(fd_FIFO_cliente, cad, sizeof(cad));
}

void CMundo::OnKeyboardDown(unsigned char key, int x, int y)
{
	switch(key)
	{
		case 'a': jugador1.velocidad.x = -1.0f; break;
		case 'd': jugador1.velocidad.x =  1.0f; break;
		case 's':
		case 'S': jugador1.velocidad.y = -4.0f; break;
		case 'w':
		case 'W': jugador1.velocidad.y =  4.0f; break;
		case 'l':
		case 'L': jugador2.velocidad.y = -4.0f; break;
		case 'o':
		case 'O': jugador2.velocidad.y =  4.0f; break;
	}
}

void CMundo::RecibeComandosJugador()
{
	if ((fd_FIFO_teclas = open("FIFO_teclas", O_RDONLY)) < 0) {
		perror("No puede abrirse el FIFO de las teclas");
	}
	while (1)
	{
		usleep(10);
		char buf[100];
		int n = read(fd_FIFO_teclas, buf, sizeof(buf));
		if (n > 0) {
			unsigned char key;
			sscanf(buf, "%c", &key);
			if (key == 's' || key == 'S') jugador1.velocidad.y = -4;
			if (key == 'w' || key == 'W') jugador1.velocidad.y =  4;
			if (key == 'l' || key == 'L') jugador2.velocidad.y = -4;
			if (key == 'o' || key == 'O') jugador2.velocidad.y =  4;
		}
	}
}

void* CMundo::hilo_comandos(void* d)
{
	CMundo* p = (CMundo*) d;
	p->RecibeComandosJugador();
	return NULL;
}

void CMundo::Init()
{
	Plano p;
	// Pared inferior
	p.x1 = -7; p.y1 = -5;
	p.x2 =  7; p.y2 = -5;
	paredes.push_back(p);

	// Pared superior
	p.x1 = -7; p.y1 = 5;
	p.x2 =  7; p.y2 = 5;
	paredes.push_back(p);

	fondo_izq.r = 0;
	fondo_izq.x1 = -7; fondo_izq.y1 = -5;
	fondo_izq.x2 = -7; fondo_izq.y2 =  5;

	fondo_dcho.r = 0;
	fondo_dcho.x1 = 7; fondo_dcho.y1 = -5;
	fondo_dcho.x2 = 7; fondo_dcho.y2 =  5;

	// Jugador 1 (izquierda)
	jugador1.g = 0;
	jugador1.x1 = -6; jugador1.y1 = -1;
	jugador1.x2 = -6; jugador1.y2 =  1;

	// Jugador 2 (derecha)
	jugador2.g = 0;
	jugador2.x1 = 6; jugador2.y1 = -1;
	jugador2.x2 = 6; jugador2.y2 =  1;

	// Abrir tubería FIFO hacia el logger
	if ((fd_FIFO = open("FIFO", O_WRONLY)) < 0) {
		perror("No puede abrirse el FIFO");
	}

	// Crear y abrir FIFO hacia el cliente
	unlink("FIFO_cliente");
	if (mkfifo("FIFO_cliente", 0600) < 0) {
		perror("No puede crearse el FIFO del cliente");
	}
	if ((fd_FIFO_cliente = open("FIFO_cliente", O_WRONLY)) < 0) {
		perror("No puede abrirse el FIFO del cliente");
	}

	// Lanzar hilo secundario para leer teclas del cliente
	pthread_create(&thid1, NULL, hilo_comandos, this);
}
