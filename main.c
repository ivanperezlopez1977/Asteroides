/*
 * Asteroids en C con raylib
 *
 * Compilar:
 *   gcc -Wall -Wextra main.c -o asteroids.exe -lraylib -lopengl32 -lgdi32 -lwinmm
 */

#include <raylib.h>
#include <math.h>     /* sinf, cosf, PI la define raylib */
#include <stdlib.h>   /* realloc, free                   */

/* ============================ CONSTANTES ============================ */

#define ANCHO 800
#define ALTO  600

/* Estrellas de fondo */
#define MAX_ESTRELLAS    100
#define VEL_MIN_ESTRELLA 20      /* píxeles por segundo */
#define VEL_MAX_ESTRELLA 90

/* Nave */
#define GIRO_VEL    4.0f         /* radianes por segundo                           */
#define ACELERACION 300.0f       /* píxeles/segundo²                               */
#define ROZAMIENTO  0.5f         /* fracción de velocidad que se pierde por segundo */

/* Balas */
#define MAX_BALAS 8
#define BALA_VEL  500.0f         /* píxeles por segundo */
#define BALA_VIDA 1.5f           /* segundos            */

/* Asteroides */
#define ASTEROIDES_INICIALES 4
#define RADIO_POR_TAMANO     15.0f   /* radio = tamano * 15 → 15, 30, 45 */
#define VEL_MIN_ASTEROIDE    40
#define VEL_MAX_ASTEROIDE    100

/* =============================== TIPOS ==============================
 * Orden: primero los tipos que no dependen de nada,
 * después los que contienen a otros. Partida siempre la última.        */

typedef enum
{
    JUGANDO,
    NIVEL_SUPERADO,
    GAME_OVER,
    VICTORIA
} Estado;

typedef struct
{
    Vector2 pos;      /* posición del centro              */
    Vector2 vel;      /* velocidad en píxeles por segundo */
    float   angulo;   /* en radianes; 0 = apunta arriba   */
} Nave;

typedef struct
{
    Vector2 pos;
    Vector2 vel;
    float   vida;     /* segundos que le quedan; <= 0 significa inactiva */
} Bala;

typedef struct
{
    float x, y;
    float vel;        /* las lentas brillan menos: parecen más lejanas */
} Estrella;

typedef enum { PEQUENO = 1, MEDIANO = 2, GRANDE = 3 } Tamano;

typedef struct
{
    Vector2 pos;
    Vector2 vel;
    Tamano  tamano;
} Asteroide;

typedef struct        /* la última: contiene a todos los demás */
{
    Estado    estado;
    Nave      nave;
    int       nivel;
    int       vidas;
    int       puntuacion;
    Estrella  estrellas[MAX_ESTRELLAS];
    Bala      balas[MAX_BALAS];

    Asteroide *asteroides;     /* array dinámico (memoria pedida con realloc) */
    int        numAsteroides;  /* cuántos hay en uso                          */
    int        capacidad;      /* cuántos caben antes de tener que crecer     */
} Partida;

/* ======================== FUNCIONES AUXILIARES ======================
 * Las más básicas: no llaman a ninguna otra función nuestra.          */

/* Gira un vector alrededor del origen. Devuelve una copia: v no cambia */
static Vector2 rotar(Vector2 v, float ang)
{
    float c = cosf(ang), s = sinf(ang);
    return (Vector2){ v.x * c - v.y * s,
                      v.x * s + v.y * c };
}

/* Si sale por un borde, entra por el contrario conservando lo que se pasó */
static void envolver(Vector2 *pos)
{
    if (pos->x < 0)     pos->x += ANCHO;
    if (pos->x > ANCHO) pos->x -= ANCHO;
    if (pos->y < 0)     pos->y += ALTO;
    if (pos->y > ALTO)  pos->y -= ALTO;
}

/* Ángulo aleatorio entre 0 y 2π */
static float anguloAleatorio(void)
{
    return GetRandomValue(0, 359) * PI / 180.0f;
}

/* =============================== LÓGICA ============================= */

/* --- Estrellas ------------------------------------------------------ */

static void crearEstrellas(Partida *p)
{
    for (int i = 0; i < MAX_ESTRELLAS; i++)
    {
        p->estrellas[i].x   = GetRandomValue(0, ANCHO);
        p->estrellas[i].y   = GetRandomValue(0, ALTO);
        p->estrellas[i].vel = GetRandomValue(VEL_MIN_ESTRELLA, VEL_MAX_ESTRELLA);
    }
}

static void moverEstrellas(Partida *p, float dt)
{
    for (int i = 0; i < MAX_ESTRELLAS; i++)
    {
        p->estrellas[i].y += p->estrellas[i].vel * dt;
        if (p->estrellas[i].y > ALTO)
        {
            p->estrellas[i].y = 0;
            p->estrellas[i].x = GetRandomValue(0, ANCHO);
        }
    }
}

/* --- Nave ----------------------------------------------------------- */

static void girarNave(Nave *n, float dt)
{
    if (IsKeyDown(KEY_LEFT))  n->angulo -= GIRO_VEL * dt;
    if (IsKeyDown(KEY_RIGHT)) n->angulo += GIRO_VEL * dt;
}

static void moverNave(Nave *n, float dt)
{
    /* 1. Empuje en la dirección a la que apunta */
    if (IsKeyDown(KEY_UP))
    {
        Vector2 dir = rotar((Vector2){ 0, -1 }, n->angulo);
        n->vel.x += dir.x * ACELERACION * dt;
        n->vel.y += dir.y * ACELERACION * dt;
    }

    /* 2. Rozamiento */
    n->vel.x *= (1.0f - ROZAMIENTO * dt);
    n->vel.y *= (1.0f - ROZAMIENTO * dt);

    /* 3. Mover y 4. envolver */
    n->pos.x += n->vel.x * dt;
    n->pos.y += n->vel.y * dt;
    envolver(&n->pos);
}

/* --- Balas (pool fijo) ---------------------------------------------- */

static void dispararBala(Partida *p)
{
    for (int i = 0; i < MAX_BALAS; i++)
    {
        Bala *b = &p->balas[i];
        if (b->vida > 0)
            continue;                                  /* ocupada */

        /* Sale de la punta de la nave: el punto local (0,-15) girado y trasladado */
        Vector2 punta = rotar((Vector2){ 0, -15 }, p->nave.angulo);
        b->pos = (Vector2){ p->nave.pos.x + punta.x, p->nave.pos.y + punta.y };

        /* Dirección de la nave × velocidad, MÁS la velocidad de la nave (una sola vez) */
        b->vel.x =  sinf(p->nave.angulo) * BALA_VEL + p->nave.vel.x;
        b->vel.y = -cosf(p->nave.angulo) * BALA_VEL + p->nave.vel.y;

        b->vida = BALA_VIDA;
        break;                                         /* una bala por pulsación */
    }
}

static void moverBalas(Partida *p, float dt)
{
    for (int i = 0; i < MAX_BALAS; i++)
    {
        Bala *b = &p->balas[i];
        if (b->vida <= 0)
            continue;

        b->pos.x += b->vel.x * dt;
        b->pos.y += b->vel.y * dt;
        envolver(&b->pos);
        b->vida -= dt;                                 /* mueren por tiempo, no por salir */
    }
}

/* --- Asteroides (array dinámico) ------------------------------------ */

/*
 * Añade un asteroide al final del array. Si no cabe, duplica la capacidad
 * con realloc (como hace List<T> en C#). Devuelve false si no hay memoria.
 */
static bool agregarAsteroide(Partida *p, Asteroide a)
{
    if (p->numAsteroides == p->capacidad)
    {
        int nuevaCap = (p->capacidad == 0) ? 8 : p->capacidad * 2;

        /* Se guarda en "nuevo": si realloc falla devuelve NULL y el bloque
         * viejo sigue siendo válido. Asignarlo directo perdería ese bloque. */
        Asteroide *nuevo = realloc(p->asteroides, nuevaCap * sizeof(Asteroide));
        if (nuevo == NULL)
            return false;

        p->asteroides = nuevo;
        p->capacidad  = nuevaCap;
    }

    p->asteroides[p->numAsteroides] = a;               /* copia al final */
    p->numAsteroides++;
    return true;
}

/* Crea un asteroide en un borde de la pantalla (lejos de la nave, que empieza
 * en el centro) con dirección y velocidad aleatorias */
static void crearAsteroideEnBorde(Partida *p, Tamano tamano)
{
    Vector2 pos;
    if (GetRandomValue(0, 1) == 0)
        pos = (Vector2){ 0, (float)GetRandomValue(0, ALTO) };   /* borde izquierdo */
    else
        pos = (Vector2){ (float)GetRandomValue(0, ANCHO), 0 };  /* borde superior  */

    float   rapidez = GetRandomValue(VEL_MIN_ASTEROIDE, VEL_MAX_ASTEROIDE);
    Vector2 dir     = rotar((Vector2){ 0, -1 }, anguloAleatorio());

    agregarAsteroide(p, (Asteroide){
        .pos    = pos,
        .vel    = { dir.x * rapidez, dir.y * rapidez },
        .tamano = tamano,
    });
}

static void moverAsteroides(Partida *p, float dt)
{
    /* Hasta numAsteroides, NO hasta capacidad: lo que hay después es basura */
    for (int i = 0; i < p->numAsteroides; i++)
    {
        Asteroide *a = &p->asteroides[i];
        a->pos.x += a->vel.x * dt;
        a->pos.y += a->vel.y * dt;
        envolver(&a->pos);
    }
}

/* --- Partida -------------------------------------------------------- */

static void actualizarJuego(Partida *p)
{
    float dt = GetFrameTime();

    girarNave(&p->nave, dt);
    moverNave(&p->nave, dt);

    if (IsKeyPressed(KEY_SPACE))
        dispararBala(p);
    moverBalas(p, dt);

    moverAsteroides(p, dt);
}

static void nuevaPartida(Partida *p)
{
    p->estado     = JUGANDO;
    p->nivel      = 0;
    p->vidas      = 3;
    p->puntuacion = 0;

    p->nave.pos    = (Vector2){ ANCHO / 2.0f, ALTO / 2.0f };
    p->nave.vel    = (Vector2){ 0, 0 };
    p->nave.angulo = 0;

    /* Sin balas vivas de la partida anterior */
    for (int i = 0; i < MAX_BALAS; i++)
        p->balas[i].vida = 0;

    /* Vaciar sin liberar: la memoria sigue siendo nuestra y se reutiliza
     * (como List<T>.Clear(): la capacidad se mantiene) */
    p->numAsteroides = 0;
    for (int i = 0; i < ASTEROIDES_INICIALES; i++)
        crearAsteroideEnBorde(p, GRANDE);

    crearEstrellas(p);
}

/* =============================== DIBUJO ============================= */

static void dibujarEstrellas(const Partida *p)
{
    for (int i = 0; i < MAX_ESTRELLAS; i++)
    {
        const Estrella *e = &p->estrellas[i];
        DrawPixel((int)e->x, (int)e->y,
                  Fade(WHITE, e->vel / (float)VEL_MAX_ESTRELLA));
    }
}

static void dibujarAsteroides(const Partida *p)
{
    for (int i = 0; i < p->numAsteroides; i++)
    {
        const Asteroide *a = &p->asteroides[i];
        DrawCircleLines((int)a->pos.x, (int)a->pos.y,
                        a->tamano * RADIO_POR_TAMANO, LIGHTGRAY);
    }
}

static void dibujarNave(const Nave *n)
{
    Vector2 forma[3] = {
        {   0, -15 },   /* punta                */
        { -10,  10 },   /* abajo a la izquierda */
        {  10,  10 },   /* abajo a la derecha   */
    };

    Vector2 v[3];
    for (int i = 0; i < 3; i++)
    {
        Vector2 r = rotar(forma[i], n->angulo);              /* 1. girar     */
        v[i] = (Vector2){ r.x + n->pos.x, r.y + n->pos.y };  /* 2. trasladar */
    }

    DrawTriangleLines(v[0], v[1], v[2], WHITE);
}

static void dibujarBalas(const Partida *p)
{
    for (int i = 0; i < MAX_BALAS; i++)
    {
        if (p->balas[i].vida > 0)
            DrawCircleV(p->balas[i].pos, 2, WHITE);
    }
}

static void dibujarJuego(const Partida *p)
{
    BeginDrawing();
    ClearBackground(BLACK);

    /* Por capas: lo primero queda al fondo */
    dibujarEstrellas(p);
    dibujarAsteroides(p);
    dibujarNave(&p->nave);
    dibujarBalas(p);

    EndDrawing();
}

/* ================================ MAIN ============================== */

int main(void)
{
    InitWindow(ANCHO, ALTO, "Asteroides");
    SetTargetFPS(60);

    /* static: vive en memoria permanente y empieza toda a cero
     * (asteroides = NULL, capacidad = 0 → el primer realloc actúa como malloc) */
    static Partida partida;
    nuevaPartida(&partida);

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        moverEstrellas(&partida, dt);       /* el fondo se mueve siempre */

        if (partida.estado == JUGANDO)
            actualizarJuego(&partida);
        else if (IsKeyPressed(KEY_ENTER))
            nuevaPartida(&partida);

        dibujarJuego(&partida);
    }

    /* Regla de oro de C: toda memoria pedida se devuelve */
    free(partida.asteroides);

    CloseWindow();
    return 0;
}