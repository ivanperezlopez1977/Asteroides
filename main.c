#include <raylib.h>
#include <math.h>     /* sinf, cosf */

/* ============================ CONSTANTES ============================ */

#define ANCHO 800
#define ALTO  600

#define GIRO_VEL 4.0f   /* radianes por segundo */

/* =============================== TIPOS ==============================
 * Orden: primero los tipos que no dependen de nada,
 * después los que contienen a otros.                                  */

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

typedef struct        /* Partida va después porque CONTIENE una Nave */
{
    Estado estado;
    Nave   nave;
    int    nivel;
    int    vidas;
    int    puntuacion;
} Partida;

/* ======================== FUNCIONES AUXILIARES ======================
 * Las más básicas primero: las que no llaman a ninguna otra nuestra.  */

static Vector2 rotar(Vector2 v, float ang)
{
    float c = cosf(ang), s = sinf(ang);
    return (Vector2){ v.x * c - v.y * s,
                      v.x * s + v.y * c };
}

/* =============================== LÓGICA ============================= */

static void girarNave(Nave *n, float dt)
{
    if (IsKeyDown(KEY_LEFT))  n->angulo -= GIRO_VEL * dt;
    if (IsKeyDown(KEY_RIGHT)) n->angulo += GIRO_VEL * dt;
}

static void actualizarJuego(Partida *p)
{
    float dt = GetFrameTime();
    girarNave(&p->nave, dt);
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
}

/* =============================== DIBUJO ============================= */

static void dibujarNave(const Nave *n)        /* usa rotar: va después de ella */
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

static void dibujarJuego(const Partida *p)
{
    BeginDrawing();
    ClearBackground(BLACK);
    dibujarNave(&p->nave);
    EndDrawing();
}

/* ================================ MAIN ============================== */

int main(void)
{
    InitWindow(ANCHO, ALTO, "Asteroides");
    SetTargetFPS(60);

    static Partida partida;
    nuevaPartida(&partida);

    while (!WindowShouldClose())
    {
        if (partida.estado == JUGANDO)
            actualizarJuego(&partida);
        else if (IsKeyPressed(KEY_ENTER))
            nuevaPartida(&partida);

        dibujarJuego(&partida);
    }

    CloseWindow();
    return 0;
}