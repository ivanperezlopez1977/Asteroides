/*
 * Asteroides en C con raylib
 *
 * Compilar (desde la carpeta del proyecto):
 *
 *   Con make:  make run      (o mingw32-make run desde PowerShell/CMD)
 *
 *   Windows (con MSYS2 UCRT64 en el PATH):
 *     gcc -Wall -Wextra main.c -o asteroides.exe -lraylib -lopengl32 -lgdi32 -lwinmm
 *
 *   Linux (con raylib instalado; -lm enlaza la biblioteca matemática):
 *     gcc -Wall -Wextra main.c -o asteroides -lraylib -lm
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
#define GIRO_VEL     4.0f        /* radianes por segundo                           */
#define ACELERACION  300.0f      /* píxeles/segundo²                               */
#define ROZAMIENTO   0.5f        /* fracción de velocidad que se pierde por segundo */
#define RADIO_NAVE   10.0f       /* para los choques: la nave se trata como un círculo */
#define INVULNERABLE 2.0f        /* segundos de protección al reaparecer           */

/* Balas */
#define MAX_BALAS 8
#define BALA_VEL  500.0f         /* píxeles por segundo */
#define BALA_VIDA 1.5f           /* segundos            */

/* Asteroides */
#define ASTEROIDES_INICIALES 4       /* en el primer nivel; uno más en cada nivel */
#define RADIO_POR_TAMANO     15.0f   /* radio = tamano * 15 → 15, 30, 45 */
#define VEL_MIN_ASTEROIDE    40
#define VEL_MAX_ASTEROIDE    100
#define VEL_POR_NIVEL        20      /* píxeles/segundo más rápidos en cada nivel */
#define VEL_POR_DIVISION     1.3f    /* los trozos salen más rápidos que el padre */
#define VERTICES_ASTEROIDE   10      /* lados del polígono irregular */
#define GIRO_MAX_ASTEROIDE   90      /* grados por segundo           */

/* Partida */
#define NUM_NIVELES     3
#define VIDAS_INICIALES 3

/* Explosiones */
#define MAX_PARTICULAS 400

/* Mensajes */
#define TAM_MENSAJE   60
#define TAM_SUBTITULO 20

/* Sonido */
#define MUESTRAS_POR_SEGUNDO 44100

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
    bool    empujando;/* para dibujar la llama del motor  */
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
    float   angulo;                       /* lo girado que está, en radianes */
    float   giro;                         /* radianes por segundo            */
    float   forma[VERTICES_ASTEROIDE];    /* cuánto sobresale cada vértice   */
} Asteroide;

typedef struct        /* un trocito de explosión */
{
    Vector2 pos;
    Vector2 vel;
    float   vida;     /* segundos que le quedan; <= 0 significa libre */
    float   vidaMax;
    Color   color;
} Particula;

typedef struct
{
    Sound disparo;
    Sound explosionGrande;
    Sound explosionMediana;
    Sound explosionPequena;
    Sound naveDestruida;
    Sound nivelSuperado;
    Sound gameOver;
    Sound victoria;
} Sonidos;

typedef struct        /* la última: contiene a todos los demás */
{
    Estado    estado;
    Nave      nave;
    float     invulnerable;    /* segundos de protección que quedan */
    int       nivel;           /* 0 = primer nivel                  */
    int       vidas;
    int       puntuacion;
    Estrella  estrellas[MAX_ESTRELLAS];
    Bala      balas[MAX_BALAS];
    Particula particulas[MAX_PARTICULAS];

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

static float radioAsteroide(const Asteroide *a)
{
    return a->tamano * RADIO_POR_TAMANO;
}

/* =============================== SONIDO =============================
 * No hay archivos .wav: generamos nosotros las muestras (los números
 * que dicen dónde está la membrana del altavoz en cada instante).     */

/* Convierte un array de muestras en un Sound y libera el array */
static Sound sonidoDesdeMuestras(short *muestras, int total)
{
    Wave onda = {
        .frameCount = (unsigned int)total,
        .sampleRate = MUESTRAS_POR_SEGUNDO,
        .sampleSize = 16,
        .channels   = 1,
        .data       = muestras,
    };

    Sound sonido = LoadSoundFromWave(onda);   /* copia los datos a la tarjeta    */
    UnloadWave(onda);                         /* y libera los nuestros (MemFree) */
    return sonido;
}

/* Onda cuadrada cuyo tono va de frecuenciaInicial a frecuenciaFinal (Hz) */
static Sound crearSonido(float frecuenciaInicial, float frecuenciaFinal, float duracion)
{
    int total = (int)(MUESTRAS_POR_SEGUNDO * duracion);
    short *muestras = MemAlloc(total * sizeof(short));   /* el malloc de raylib */
    float fase = 0.0f;

    for (int i = 0; i < total; i++)
    {
        float progreso   = (float)i / total;
        float frecuencia = frecuenciaInicial + (frecuenciaFinal - frecuenciaInicial) * progreso;

        fase += frecuencia / MUESTRAS_POR_SEGUNDO;
        if (fase >= 1.0f) fase -= 1.0f;

        float valor   = (fase < 0.5f) ? 1.0f : -1.0f;
        float volumen = 0.25f * (1.0f - progreso);

        muestras[i] = (short)(valor * volumen * 32767);
    }

    return sonidoDesdeMuestras(muestras, total);
}

/*
 * Explosión: ruido aleatorio. Cada valor al azar se repite durante "paso"
 * muestras; como el paso crece, empieza siseante y acaba retumbando.
 * Un paso mayor da un sonido más grave: así las rocas grandes "pesan" más.
 */
static Sound crearRuido(float duracion, int pasoInicial, int pasoFinal)
{
    int total = (int)(MUESTRAS_POR_SEGUNDO * duracion);
    short *muestras = MemAlloc(total * sizeof(short));
    float valor = 0.0f;

    for (int i = 0; i < total; i++)
    {
        float progreso = (float)i / total;
        int paso = pasoInicial + (int)((pasoFinal - pasoInicial) * progreso);

        if (i % paso == 0)
            valor = GetRandomValue(-1000, 1000) / 1000.0f;

        float volumen = 0.4f * (1.0f - progreso) * (1.0f - progreso);
        muestras[i] = (short)(valor * volumen * 32767);
    }

    return sonidoDesdeMuestras(muestras, total);
}

static Sonidos cargarSonidos(void)
{
    Sonidos s;
    s.disparo          = crearSonido(900.0f, 200.0f, 0.10f);
    s.explosionGrande  = crearRuido(0.70f, 8, 140);
    s.explosionMediana = crearRuido(0.45f, 4, 80);
    s.explosionPequena = crearRuido(0.25f, 2, 40);
    s.naveDestruida    = crearRuido(1.00f, 3, 160);
    s.nivelSuperado    = crearSonido(440.0f, 1320.0f, 0.60f);
    s.gameOver         = crearSonido(300.0f,   60.0f, 1.20f);
    s.victoria         = crearSonido(330.0f, 1760.0f, 1.00f);
    return s;
}

/* Todo lo que se carga se descarga */
static void descargarSonidos(Sonidos *s)
{
    UnloadSound(s->disparo);
    UnloadSound(s->explosionGrande);
    UnloadSound(s->explosionMediana);
    UnloadSound(s->explosionPequena);
    UnloadSound(s->naveDestruida);
    UnloadSound(s->nivelSuperado);
    UnloadSound(s->gameOver);
    UnloadSound(s->victoria);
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

/* --- Explosiones (pool fijo) ---------------------------------------- */

/* Lanza "cantidad" partículas desde "pos" en direcciones al azar */
static void crearExplosion(Partida *p, Vector2 pos, Color color, int cantidad)
{
    int creadas = 0;

    for (int i = 0; i < MAX_PARTICULAS && creadas < cantidad; i++)
    {
        Particula *pt = &p->particulas[i];
        if (pt->vida > 0)
            continue;                                  /* ocupada */

        Vector2 dir     = rotar((Vector2){ 0, -1 }, anguloAleatorio());
        float   rapidez = GetRandomValue(30, 220);     /* píxeles por segundo */

        pt->pos     = pos;
        pt->vel     = (Vector2){ dir.x * rapidez, dir.y * rapidez };
        pt->vidaMax = GetRandomValue(40, 100) / 100.0f; /* de 0,4 a 1 segundo */
        pt->vida    = pt->vidaMax;
        pt->color   = color;
        creadas++;
    }
}

static void moverParticulas(Partida *p, float dt)
{
    for (int i = 0; i < MAX_PARTICULAS; i++)
    {
        Particula *pt = &p->particulas[i];
        if (pt->vida <= 0)
            continue;

        pt->pos.x += pt->vel.x * dt;
        pt->pos.y += pt->vel.y * dt;
        pt->vel.x *= (1.0f - 2.0f * dt);               /* van frenando */
        pt->vel.y *= (1.0f - 2.0f * dt);
        pt->vida  -= dt;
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
    n->empujando = IsKeyDown(KEY_UP);
    if (n->empujando)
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

/* Nave quieta en el centro, apuntando hacia arriba */
static void colocarNave(Nave *n)
{
    n->pos       = (Vector2){ ANCHO / 2.0f, ALTO / 2.0f };
    n->vel       = (Vector2){ 0, 0 };
    n->angulo    = 0;
    n->empujando = false;
}

/* --- Balas (pool fijo) ---------------------------------------------- */

static void dispararBala(Partida *p, const Sonidos *s)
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
        PlaySound(s->disparo);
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

/*
 * Quita el asteroide i en O(1): el último ocupa su hueco.
 * El orden cambia, pero aquí no importa (como RemoveAt con "swap").
 * Ojo: cualquier puntero a p->asteroides[i] apunta ahora a otro asteroide.
 */
static void eliminarAsteroide(Partida *p, int i)
{
    p->asteroides[i] = p->asteroides[p->numAsteroides - 1];
    p->numAsteroides--;
}

/* Crea un asteroide en "pos" con forma, giro y dirección al azar */
static void crearAsteroide(Partida *p, Vector2 pos, Tamano tamano, float rapidez)
{
    Asteroide a = {
        .pos    = pos,
        .tamano = tamano,
        .angulo = anguloAleatorio(),
        .giro   = GetRandomValue(-GIRO_MAX_ASTEROIDE, GIRO_MAX_ASTEROIDE) * PI / 180.0f,
    };

    Vector2 dir = rotar((Vector2){ 0, -1 }, anguloAleatorio());
    a.vel = (Vector2){ dir.x * rapidez, dir.y * rapidez };

    /* Cada vértice sobresale entre un 75 % y un 120 % del radio: roca irregular */
    for (int k = 0; k < VERTICES_ASTEROIDE; k++)
        a.forma[k] = GetRandomValue(75, 120) / 100.0f;

    agregarAsteroide(p, a);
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

    float rapidez = GetRandomValue(VEL_MIN_ASTEROIDE, VEL_MAX_ASTEROIDE)
                  + p->nivel * VEL_POR_NIVEL;
    crearAsteroide(p, pos, tamano, rapidez);
}

static void moverAsteroides(Partida *p, float dt)
{
    /* Hasta numAsteroides, NO hasta capacidad: lo que hay después es basura */
    for (int i = 0; i < p->numAsteroides; i++)
    {
        Asteroide *a = &p->asteroides[i];
        a->pos.x  += a->vel.x * dt;
        a->pos.y  += a->vel.y * dt;
        a->angulo += a->giro * dt;
        envolver(&a->pos);
    }
}

/*
 * Rompe el asteroide i: explota y, si no era pequeño, se parte en dos
 * del tamaño inferior, más rápidos.
 *
 * Primero COPIAMOS el asteroide: eliminarAsteroide mueve otro a su hueco y
 * agregarAsteroide puede hacer realloc (el array cambia de sitio), así que
 * un puntero a p->asteroides[i] dejaría de ser válido.
 */
static void romperAsteroide(Partida *p, int i, const Sonidos *s)
{
    Asteroide roto = p->asteroides[i];
    eliminarAsteroide(p, i);

    crearExplosion(p, roto.pos, LIGHTGRAY, roto.tamano * 10);
    crearExplosion(p, roto.pos, BEIGE,     roto.tamano * 5);

    switch (roto.tamano)
    {
        case GRANDE:  PlaySound(s->explosionGrande);  break;
        case MEDIANO: PlaySound(s->explosionMediana); break;
        case PEQUENO: PlaySound(s->explosionPequena); break;
    }

    if (roto.tamano > PEQUENO)
    {
        float rapidez = sqrtf(roto.vel.x * roto.vel.x + roto.vel.y * roto.vel.y)
                      * VEL_POR_DIVISION;
        for (int k = 0; k < 2; k++)
            crearAsteroide(p, roto.pos, roto.tamano - 1, rapidez);
    }
}

/* --- Choques -------------------------------------------------------- */

/* Puntos por tamaño: los pequeños valen más porque son difíciles de acertar */
static int puntosPorTamano(Tamano t)
{
    switch (t)
    {
        case GRANDE:  return 20;
        case MEDIANO: return 50;
        default:      return 100;
    }
}

/* ¿Alguna bala ha alcanzado a un asteroide? */
static void comprobarBalas(Partida *p, const Sonidos *s)
{
    for (int b = 0; b < MAX_BALAS; b++)
    {
        Bala *bala = &p->balas[b];
        if (bala->vida <= 0)
            continue;

        for (int i = 0; i < p->numAsteroides; i++)
        {
            const Asteroide *a = &p->asteroides[i];
            if (CheckCollisionPointCircle(bala->pos, a->pos, radioAsteroide(a)))
            {
                bala->vida = 0;
                p->puntuacion += puntosPorTamano(a->tamano);
                romperAsteroide(p, i, s);   /* "a" ya no es válido después */
                break;                      /* esta bala ya no existe       */
            }
        }
    }
}

/* ¿Ha chocado la nave contra un asteroide? */
static void comprobarNave(Partida *p, const Sonidos *s)
{
    if (p->invulnerable > 0)
        return;

    for (int i = 0; i < p->numAsteroides; i++)
    {
        const Asteroide *a = &p->asteroides[i];
        if (!CheckCollisionCircles(p->nave.pos, RADIO_NAVE, a->pos, radioAsteroide(a)))
            continue;

        /* La nave estalla y el asteroide también se rompe */
        crearExplosion(p, p->nave.pos, WHITE,   40);
        crearExplosion(p, p->nave.pos, SKYBLUE, 30);
        crearExplosion(p, p->nave.pos, ORANGE,  30);
        PlaySound(s->naveDestruida);
        romperAsteroide(p, i, s);

        p->vidas--;
        if (p->vidas <= 0)
        {
            p->estado = GAME_OVER;
            PlaySound(s->gameOver);
        }
        else
        {
            colocarNave(&p->nave);                     /* reaparece en el centro */
            p->invulnerable = INVULNERABLE;
        }
        return;
    }
}

/* --- Partida -------------------------------------------------------- */

static void actualizarJuego(Partida *p, const Sonidos *s, float dt)
{
    girarNave(&p->nave, dt);
    moverNave(&p->nave, dt);

    if (IsKeyPressed(KEY_SPACE))
        dispararBala(p, s);
    moverBalas(p, dt);

    moverAsteroides(p, dt);

    comprobarBalas(p, s);
    comprobarNave(p, s);

    if (p->invulnerable > 0)
        p->invulnerable -= dt;

    if (p->estado == JUGANDO && p->numAsteroides == 0)
    {
        if (p->nivel == NUM_NIVELES - 1)
        {
            p->estado = VICTORIA;
            PlaySound(s->victoria);
        }
        else
        {
            p->estado = NIVEL_SUPERADO;
            PlaySound(s->nivelSuperado);
        }
    }
}

/* Prepara el nivel actual: nave al centro, sin balas y asteroides nuevos */
static void empezarNivel(Partida *p)
{
    p->estado       = JUGANDO;
    p->invulnerable = 0;
    colocarNave(&p->nave);

    /* Sin balas vivas del nivel anterior */
    for (int i = 0; i < MAX_BALAS; i++)
        p->balas[i].vida = 0;

    /* Vaciar sin liberar: la memoria sigue siendo nuestra y se reutiliza
     * (como List<T>.Clear(): la capacidad se mantiene) */
    p->numAsteroides = 0;
    for (int i = 0; i < ASTEROIDES_INICIALES + p->nivel; i++)
        crearAsteroideEnBorde(p, GRANDE);
}

static void nuevaPartida(Partida *p)
{
    p->nivel      = 0;
    p->vidas      = VIDAS_INICIALES;
    p->puntuacion = 0;

    for (int i = 0; i < MAX_PARTICULAS; i++)
        p->particulas[i].vida = 0;

    crearEstrellas(p);
    empezarNivel(p);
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

/* Cada asteroide es un polígono irregular: unimos sus vértices con líneas */
static void dibujarAsteroides(const Partida *p)
{
    for (int i = 0; i < p->numAsteroides; i++)
    {
        const Asteroide *a = &p->asteroides[i];
        float radio = radioAsteroide(a);
        Vector2 v[VERTICES_ASTEROIDE];

        for (int k = 0; k < VERTICES_ASTEROIDE; k++)
        {
            float ang = a->angulo + k * 2.0f * PI / VERTICES_ASTEROIDE;
            float r   = radio * a->forma[k];
            v[k] = (Vector2){ a->pos.x + cosf(ang) * r,
                              a->pos.y + sinf(ang) * r };
        }

        for (int k = 0; k < VERTICES_ASTEROIDE; k++)
            DrawLineV(v[k], v[(k + 1) % VERTICES_ASTEROIDE], LIGHTGRAY);  /* % cierra el polígono */
    }
}

/* Gira y traslada los puntos de "forma" según la nave, y une los tres */
static void dibujarTriangulo(const Nave *n, const Vector2 forma[3], Color color)
{
    Vector2 v[3];
    for (int i = 0; i < 3; i++)
    {
        Vector2 r = rotar(forma[i], n->angulo);              /* 1. girar     */
        v[i] = (Vector2){ r.x + n->pos.x, r.y + n->pos.y };  /* 2. trasladar */
    }

    DrawTriangleLines(v[0], v[1], v[2], color);
}

static void dibujarNave(const Partida *p)
{
    if (p->estado == GAME_OVER)
        return;                                        /* ha estallado */

    /* Mientras es invulnerable, parpadea (visible la mitad del tiempo) */
    if (p->invulnerable > 0 && (int)(p->invulnerable * 10) % 2 == 1)
        return;

    const Vector2 casco[3] = {
        {   0, -15 },   /* punta                */
        { -10,  10 },   /* abajo a la izquierda */
        {  10,  10 },   /* abajo a la derecha   */
    };
    dibujarTriangulo(&p->nave, casco, WHITE);

    /* Llama del motor: su largo cambia al azar en cada fotograma */
    if (p->nave.empujando)
    {
        const Vector2 llama[3] = {
            { -5, 10 },
            {  5, 10 },
            {  0, 14 + (float)GetRandomValue(0, 8) },
        };
        dibujarTriangulo(&p->nave, llama, ORANGE);
    }
}

static void dibujarBalas(const Partida *p)
{
    for (int i = 0; i < MAX_BALAS; i++)
    {
        if (p->balas[i].vida > 0)
            DrawCircleV(p->balas[i].pos, 2, WHITE);
    }
}

static void dibujarParticulas(const Partida *p)
{
    for (int i = 0; i < MAX_PARTICULAS; i++)
    {
        const Particula *pt = &p->particulas[i];
        if (pt->vida > 0)
            DrawRectangle((int)pt->pos.x, (int)pt->pos.y, 3, 3,
                          Fade(pt->color, pt->vida / pt->vidaMax));
    }
}

static void dibujarMensaje(const char *msg, Color color, const char *subtitulo)
{
    /* Banda semitransparente para que el texto se lea sobre el juego */
    DrawRectangle(0, ALTO / 2 - TAM_MENSAJE, ANCHO, TAM_MENSAJE * 2 + 40, Fade(BLACK, 0.6f));

    int anchoTexto = MeasureText(msg, TAM_MENSAJE);
    DrawText(msg, (ANCHO - anchoTexto) / 2, ALTO / 2 - TAM_MENSAJE / 2, TAM_MENSAJE, color);

    int anchoSub = MeasureText(subtitulo, TAM_SUBTITULO);
    DrawText(subtitulo, (ANCHO - anchoSub) / 2, ALTO / 2 + TAM_MENSAJE / 2 + 20,
             TAM_SUBTITULO, LIGHTGRAY);
}

static void dibujarJuego(const Partida *p)
{
    BeginDrawing();
    ClearBackground(BLACK);

    /* Por capas: lo primero queda al fondo */
    dibujarEstrellas(p);
    dibujarAsteroides(p);
    dibujarParticulas(p);
    dibujarNave(p);
    dibujarBalas(p);

    DrawText(TextFormat("Nivel: %d/%d   Vidas: %d   Puntos: %d",
                        p->nivel + 1, NUM_NIVELES, p->vidas, p->puntuacion),
             10, 10, 20, WHITE);

    switch (p->estado)
    {
        case NIVEL_SUPERADO:
            dibujarMensaje(TextFormat("NIVEL %d SUPERADO", p->nivel + 1), YELLOW,
                           "Pulsa ENTER para continuar");
            break;
        case GAME_OVER:
            dibujarMensaje("GAME OVER", RED, "Pulsa ENTER para volver a jugar");
            break;
        case VICTORIA:
            dibujarMensaje("VICTORIA", GREEN, "Pulsa ENTER para volver a jugar");
            break;
        default:
            break;
    }

    EndDrawing();
}

/* ================================ MAIN ============================== */

int main(void)
{
    InitWindow(ANCHO, ALTO, "Asteroides");
    InitAudioDevice();                      /* abre la tarjeta de sonido */
    SetTargetFPS(60);

    Sonidos sonidos = cargarSonidos();

    /* static: vive en memoria permanente y empieza toda a cero
     * (asteroides = NULL, capacidad = 0 → el primer realloc actúa como malloc) */
    static Partida partida;
    nuevaPartida(&partida);

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        /* El fondo y las explosiones se mueven siempre, también en los mensajes */
        moverEstrellas(&partida, dt);
        moverParticulas(&partida, dt);

        if (partida.estado == JUGANDO)
        {
            actualizarJuego(&partida, &sonidos, dt);
        }
        else if (IsKeyPressed(KEY_ENTER))
        {
            if (partida.estado == NIVEL_SUPERADO)
            {
                partida.nivel++;
                empezarNivel(&partida);
            }
            else
            {
                nuevaPartida(&partida);     /* GAME_OVER o VICTORIA */
            }
        }

        dibujarJuego(&partida);
    }

    /* Regla de oro de C: toda memoria pedida se devuelve */
    free(partida.asteroides);
    descargarSonidos(&sonidos);

    CloseAudioDevice();
    CloseWindow();
    return 0;
}
