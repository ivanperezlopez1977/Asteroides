#include <raylib.h>
#include <math.h>     /* sinf, cosf */

/* ============================ CONSTANTES ============================ */

#define ANCHO 800
#define ALTO  600

#define MAX_ESTRELLAS 100
#define VEL_MIN_ESTRELLA 20    /* píxeles por segundo (sección de constantes) */
#define VEL_MAX_ESTRELLA 90

#define GIRO_VEL 4.0f   /* radianes por segundo */

#define ACELERACION 300.0f   /* píxeles/segundo² */
#define ROZAMIENTO  0.5f     /* fracción de velocidad que se pierde por segundo */

#define MAX_BALAS   8
#define BALA_VEL    500.0f   /* píxeles por segundo */
#define BALA_VIDA   1.5f     /* segundos            */

/* =============================== TIPOS ==============================
 * Orden: primero los tipos que no dependen de nada,
 * después los que contienen a otros.                                  */

 typedef struct
{
    Vector2 pos;
    Vector2 vel;
    float   vida;     /* segundos que le quedan; <= 0 significa inactiva */
} Bala;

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
    float x, y;
    float vel;        /* Las lejanas van más despacio y brillan menos */
} Estrella;

typedef struct        /* Partida va después porque CONTIENE una Nave */
{
    Estado estado;
    Nave   nave;
    int    nivel;
    int    vidas;
    int    puntuacion;
    Estrella estrellas[MAX_ESTRELLAS];
    Bala balas[MAX_BALAS];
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

static void dispararBala(Partida *p)
{
    for (int i = 0; i < MAX_BALAS; i++)
    {
        if (p->balas[i].vida <= 0)   /* bala inactiva */
        {
            p->balas[i].pos = p->nave.pos;
            p->balas[i].vel.x = sinf(p->nave.angulo) * BALA_VEL;
            p->balas[i].vel.y = -cosf(p->nave.angulo) * BALA_VEL;
            p->balas[i].vida = BALA_VIDA;
            break;   /* solo dispara una bala por fotograma */
        }
    }
}

static void dibujarBalas(const Partida *p)
{
    for (int i = 0; i < MAX_BALAS; i++)
    {
        if (p->balas[i].vida > 0)
            DrawCircle((int)p->balas[i].pos.x, (int)p->balas[i].pos.y, 3, WHITE);
    }
}

static void moverBalas(Partida *p, float dt)
{
    for (int i = 0; i < MAX_BALAS; i++)
    {
        if (p->balas[i].vida > 0)
        {
            p->balas[i].pos.x += p->balas[i].vel.x * dt;
            p->balas[i].pos.y += p->balas[i].vel.y * dt;
            p->balas[i].vida -= dt;

            /* Desactiva la bala si sale de la pantalla */
            if (p->balas[i].pos.x < 0 || p->balas[i].pos.x > ANCHO ||
                p->balas[i].pos.y < 0 || p->balas[i].pos.y > ALTO)
            {
                p->balas[i].vida = 0;
            }
        }
    }
}

static void crearEstrellas(Partida *p)
{
    for (int i = 0; i < MAX_ESTRELLAS; i++)
    {
        p->estrellas[i].x   = GetRandomValue(0, ANCHO);
        p->estrellas[i].y   = GetRandomValue(0, ALTO);
        p->estrellas[i].vel = GetRandomValue(VEL_MIN_ESTRELLA, VEL_MAX_ESTRELLA);
    }
}

static void moverEstrellas(Partida *p, float dt)          /* dt aquí: movimiento */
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

static void dibujarEstrellas(const Partida *p)            /* sin dt: solo brillo */
{
    for (int i = 0; i < MAX_ESTRELLAS; i++)
    {
        const Estrella *e = &p->estrellas[i];
        DrawPixel((int)e->x, (int)e->y,
                  Fade(WHITE, e->vel / (float)VEL_MAX_ESTRELLA));   /* 0,22 … 1 */
    }
}  

static void girarNave(Nave *n, float dt)
{
    if (IsKeyDown(KEY_LEFT))  n->angulo -= GIRO_VEL * dt;
    if (IsKeyDown(KEY_RIGHT)) n->angulo += GIRO_VEL * dt;
}

static void envolver(Vector2 *pos)
{
    /* si pos->x < 0      → sumarle ANCHO
       si pos->x > ANCHO  → restarle ANCHO
       lo mismo con y y ALTO              */
    if (pos->x < 0)      pos->x += ANCHO;
    if (pos->x > ANCHO)  pos->x -= ANCHO;
    if (pos->y < 0)      pos->y += ALTO;
    if (pos->y > ALTO)  pos->y -= ALTO;
}

static void moverNave(Nave *n, float dt)
{
    /* 1. Si se pulsa arriba: calcular dir (la línea de arriba)
          y sumar a vel.x y vel.y   dir × ACELERACION × dt     */

    if (IsKeyDown(KEY_UP))
    {
        Vector2 dir = rotar((Vector2){ 0, -1 }, n->angulo);
        n->vel.x += dir.x * ACELERACION * dt;
        n->vel.y += dir.y * ACELERACION * dt;
    }

    /* 2. Rozamiento: multiplicar vel.x y vel.y por (1 - ROZAMIENTO * dt) */
    n->vel.x *= (1.0f - ROZAMIENTO * dt);
    n->vel.y *= (1.0f - ROZAMIENTO * dt);

    /* 3. Mover: sumar a pos.x y pos.y   vel × dt               */
    n->pos.x += n->vel.x * dt;
    n->pos.y += n->vel.y * dt;

    /* 4. Envolver: si sale por un lado, que entre por el otro */
    envolver(&n->pos);
}

static void actualizarJuego(Partida *p)
{
    float dt = GetFrameTime();
    girarNave(&p->nave, dt);
    moverNave(&p->nave, dt);
    moverBalas(p, dt);

    if (IsKeyPressed(KEY_SPACE))
        dispararBala(p);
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

    crearEstrellas(p);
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
    dibujarEstrellas(p);
    dibujarNave(&p->nave);
    dibujarBalas(p);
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
        
        moverEstrellas(&partida, GetFrameTime());   /* animar el fondo aunque haya mensaje */
    }

    CloseWindow();
    return 0;
}