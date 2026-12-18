#include "raylib.h"
#include <cmath>
#include <vector>

// ---------- Constants ----------
const int screenWidth = 1000;
const int screenHeight = 600;
const int levelWidth = 3000;

const float playerSpeed = 320.0f;
const float gravity = 1800.0f;
const float jumpForce = -680.0f;
const float doubleJumpForce = -600.0f;
const float coinRadius = 12.0f;
const float coyoteDuration = 0.10f;
const float jumpBufferDuration = 0.12f;

// ---------- Types ----------
enum GameState
{
    STATE_TITLE,
    STATE_PLAYING,
    STATE_WIN,
    STATE_GAME_OVER
};

struct Platform
{
    Rectangle rect;
    bool moving;
    float startX;
    float endX;
    float speed;
    float deltaX;
};

struct Player
{
    Rectangle rect;
    float velocityY;
    float previousBottom;
    bool onGround;
    int jumpsLeft;
    float coyoteTimer;
    float jumpBufferTimer;
    int lives;
    float invincibleTimer;
    bool facingRight;
    float squashX;
    float squashY;
};

struct Coin
{
    Vector2 basePosition;
    Vector2 position;
    bool collected;
    float phase;
};

struct Enemy
{
    Rectangle rect;
    float speed;
    float leftLimit;
    float rightLimit;
    bool alive;
};

struct Spike
{
    Rectangle rect;
};

struct Particle
{
    Vector2 pos;
    Vector2 vel;
    Color color;
    float life;
    float maxLife;
    float size;
};

struct FloatingText
{
    Vector2 pos;
    const char *text;
    Color color;
    float life;
    float maxLife;
};

struct Cloud
{
    float x;
    float y;
    float speed;
    float scale;
};

struct Assets
{
    Texture2D player;
    Texture2D enemy;
    Texture2D coin;
    Texture2D heart;
    Texture2D flag;
};

// ---------- Sprite creation ----------
Color CharToColor(char c)
{
    switch (c)
    {
        case 'D': return DARKBLUE;
        case 'B': return BLUE;
        case 'W': return WHITE;
        case 'K': return BLACK;
        case 'p': return DARKPURPLE;
        case 'P': return PURPLE;
        case 'y': return ORANGE;
        case 'Y': return GOLD;
        case 'R': return RED;
        case 'r': return MAROON;
        case 'G': return GREEN;
        case 'g': return DARKGREEN;
        case 'S': return LIGHTGRAY;
        default:  return BLANK;
    }
}

Texture2D CreateSprite(const char *rows[], int width, int height)
{
    Image img = GenImageColor(width, height, BLANK);

    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            ImageDrawPixel(&img, x, y, CharToColor(rows[y][x]));
        }
    }

    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);

    SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    return tex;
}

Assets LoadAssets()
{
    const char *playerArt[] = {
        "..DDDDDD..",
        ".DBBBBBBD.",
        "DBBBBBBBBD",
        "DBWWBBWWBD",
        "DBWKBBWKBD",
        "DBBBBBBBBD",
        "DBBDDDDBBD",
        ".DBBBBBBD.",
        ".DDD..DDD.",
        ".DDD..DDD."
    };

    const char *enemyArt[] = {
        "..pppppp..",
        ".pPPPPPPp.",
        "pPPPPPPPPp",
        "pPWKPPWKPp",
        "pPPPPPPPPp",
        "pPPPKKPPPp",
        "pPPPPPPPPp",
        ".pppppppp."
    };

    const char *coinArt[] = {
        "..yyyy..",
        ".yYYYYy.",
        "yYYWYYYy",
        "yYYYYYYy",
        "yYYYYYYy",
        "yYYYYYYy",
        ".yYYYYy.",
        "..yyyy.."
    };

    const char *heartArt[] = {
        ".rr..rr.",
        "rRRrrRRr",
        "rRRRRRRr",
        "rRRRRRRr",
        ".rRRRRr.",
        "..rRRr..",
        "...rr..."
    };

    const char *flagArt[] = {
        "SGGGGGG.",
        "SGGGGGGg",
        "SGGGGGG.",
        "S.......",
        "S.......",
        "S.......",
        "S.......",
        "S......."
    };

    Assets a;
    a.player = CreateSprite(playerArt, 10, 10);
    a.enemy  = CreateSprite(enemyArt, 10, 8);
    a.coin   = CreateSprite(coinArt, 8, 8);
    a.heart  = CreateSprite(heartArt, 8, 7);
    a.flag   = CreateSprite(flagArt, 8, 8);
    return a;
}

void UnloadAssets(Assets &assets)
{
    UnloadTexture(assets.player);
    UnloadTexture(assets.enemy);
    UnloadTexture(assets.coin);
    UnloadTexture(assets.heart);
    UnloadTexture(assets.flag);
}

// ---------- Helpers ----------
void SpawnParticles(std::vector<Particle> &particles, Vector2 pos, Color color, int count, float speed)
{
    for (int i = 0; i < count; i++)
    {
        float angle = (float)GetRandomValue(0, 360) * DEG2RAD;
        float mag = speed * ((float)GetRandomValue(40, 100) / 100.0f);
        Particle p;
        p.pos = pos;
        p.vel = { cosf(angle) * mag, sinf(angle) * mag - 60.0f };
        p.color = color;
        p.maxLife = (float)GetRandomValue(25, 55) / 100.0f;
        p.life = p.maxLife;
        p.size = (float)GetRandomValue(3, 6);
        particles.push_back(p);
    }
}

void SpawnFloatingText(std::vector<FloatingText> &texts, Vector2 pos, const char *msg, Color color)
{
    FloatingText ft;
    ft.pos = pos;
    ft.text = msg;
    ft.color = color;
    ft.maxLife = 0.8f;
    ft.life = ft.maxLife;
    texts.push_back(ft);
}

// ---------- Level Setup ----------
void ResetLevel(Player &player,
                std::vector<Platform> &platforms,
                std::vector<Coin> &coins,
                std::vector<Enemy> &enemies,
                std::vector<Spike> &spikes,
                std::vector<Particle> &particles,
                std::vector<FloatingText> &texts,
                int &score,
                int &stomps,
                float &elapsedTime)
{
    player = {{40, 500, 40, 40}, 0.0f, 540.0f, false, 2, 0.0f, 0.0f, 3, 0.0f, true, 1.0f, 1.0f};
    score = 0;
    stomps = 0;
    elapsedTime = 0.0f;
    particles.clear();
    texts.clear();

    platforms = {
        {{0,    540, 3000, 60}, false, 0, 0, 0, 0},
        {{150,  430, 200,  20}, false, 0, 0, 0, 0},
        {{450,  340, 200,  20}, false, 0, 0, 0, 0},
        {{750,  250, 200,  20}, false, 0, 0, 0, 0},
        {{1030, 390, 160,  20}, true,  1030, 1230, 110.0f, 0},
        {{1380, 320, 200,  20}, false, 0, 0, 0, 0},
        {{1650, 430, 250,  20}, false, 0, 0, 0, 0},
        {{1950, 340, 180,  20}, true,  1950, 2130, 120.0f, 0},
        {{2280, 250, 200,  20}, false, 0, 0, 0, 0},
        {{2550, 380, 250,  20}, false, 0, 0, 0, 0}
    };

    coins = {
        {{250,  400}, {250,  400}, false, 0.0f},
        {{550,  310}, {550,  310}, false, 0.5f},
        {{850,  220}, {850,  220}, false, 1.0f},
        {{1150, 340}, {1150, 340}, false, 1.5f},
        {{1480, 290}, {1480, 290}, false, 2.0f},
        {{1775, 400}, {1775, 400}, false, 2.5f},
        {{2050, 290}, {2050, 290}, false, 3.0f},
        {{2380, 220}, {2380, 220}, false, 3.5f},
        {{2675, 350}, {2675, 350}, false, 4.0f},
        {{500,  510}, {500,  510}, false, 4.5f},
        {{1200, 510}, {1200, 510}, false, 5.0f},
        {{1900, 510}, {1900, 510}, false, 5.5f},
        {{2500, 510}, {2500, 510}, false, 6.0f}
    };

    enemies = {
        {{200,  400, 40, 30},  80.0f,  150.0f,  350.0f, true},
        {{500,  310, 40, 30}, 100.0f,  450.0f,  650.0f, true},
        {{600,  510, 40, 30}, 120.0f,  350.0f,  900.0f, true},
        {{1420, 290, 40, 30},  95.0f, 1380.0f, 1580.0f, true},
        {{1500, 510, 40, 30}, 140.0f, 1300.0f, 1800.0f, true},
        {{1700, 400, 40, 30}, 100.0f, 1650.0f, 1900.0f, true},
        {{2300, 220, 40, 30}, 100.0f, 2280.0f, 2480.0f, true},
        {{2600, 510, 40, 30}, 135.0f, 2400.0f, 2820.0f, true}
    };

    spikes = {
        {{940,  524, 60, 16}},
        {{1820, 524, 60, 16}},
        {{2200, 524, 60, 16}}
    };
}

// ---------- Game Update ----------
void UpdatePlatforms(std::vector<Platform> &platforms, float dt)
{
    for (Platform &p : platforms)
    {
        p.deltaX = 0.0f;
        if (!p.moving) continue;

        float oldX = p.rect.x;
        p.rect.x += p.speed * dt;
        if (p.rect.x < p.startX)
        {
            p.rect.x = p.startX;
            p.speed = -p.speed;
        }
        else if (p.rect.x > p.endX)
        {
            p.rect.x = p.endX;
            p.speed = -p.speed;
        }
        p.deltaX = p.rect.x - oldX;
    }
}

void UpdatePlayer(Player &player, const std::vector<Platform> &platforms, std::vector<Particle> &particles, float dt)
{
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D))
    {
        player.rect.x += playerSpeed * dt;
        player.facingRight = true;
    }
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A))
    {
        player.rect.x -= playerSpeed * dt;
        player.facingRight = false;
    }

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_SPACE))
    {
        player.jumpBufferTimer = jumpBufferDuration;
    }
    else if (player.jumpBufferTimer > 0)
    {
        player.jumpBufferTimer -= dt;
    }

    if (player.onGround)
    {
        player.coyoteTimer = coyoteDuration;
        player.jumpsLeft = 2;
    }
    else if (player.coyoteTimer > 0)
    {
        player.coyoteTimer -= dt;
    }

    if (player.jumpBufferTimer > 0)
    {
        if (player.coyoteTimer > 0)
        {
            player.velocityY = jumpForce;
            player.onGround = false;
            player.coyoteTimer = 0.0f;
            player.jumpBufferTimer = 0.0f;
            player.jumpsLeft = 1;
            player.squashX = 0.78f;
            player.squashY = 1.25f;
            SpawnParticles(particles, {player.rect.x + player.rect.width / 2, player.rect.y + player.rect.height}, LIGHTGRAY, 6, 90.0f);
        }
        else if (player.jumpsLeft > 0)
        {
            player.velocityY = doubleJumpForce;
            player.jumpBufferTimer = 0.0f;
            player.jumpsLeft--;
            player.squashX = 0.80f;
            player.squashY = 1.22f;
            SpawnParticles(particles, {player.rect.x + player.rect.width / 2, player.rect.y + player.rect.height}, SKYBLUE, 8, 110.0f);
        }
    }

    player.previousBottom = player.rect.y + player.rect.height;
    player.velocityY += gravity * dt;
    player.rect.y += player.velocityY * dt;

    bool wasOnGround = player.onGround;
    player.onGround = false;

    for (const Platform &plat : platforms)
    {
        Rectangle p = plat.rect;
        bool overlapsHorizontally =
            player.rect.x + player.rect.width > p.x && player.rect.x < p.x + p.width;
        float currentBottom = player.rect.y + player.rect.height;

        if (overlapsHorizontally && player.velocityY >= 0 &&
            player.previousBottom <= p.y + 4.0f && currentBottom >= p.y)
        {
            player.rect.y = p.y - player.rect.height;
            player.velocityY = 0.0f;
            player.onGround = true;
            player.rect.x += plat.deltaX;

            if (!wasOnGround)
            {
                player.squashX = 1.22f;
                player.squashY = 0.80f;
            }
        }
    }

    if (player.rect.x < 0) player.rect.x = 0;
    if (player.rect.x + player.rect.width > levelWidth)
        player.rect.x = levelWidth - player.rect.width;

    if (player.rect.y < 0)
    {
        player.rect.y = 0;
        player.velocityY = 0.0f;
    }

    if (player.invincibleTimer > 0) player.invincibleTimer -= dt;

    // Smoothly return squash/stretch to 1.0
    player.squashX += (1.0f - player.squashX) * 14.0f * dt;
    player.squashY += (1.0f - player.squashY) * 14.0f * dt;
}

void UpdateCoins(std::vector<Coin> &coins, const Player &player, int &score,
                 std::vector<Particle> &particles, std::vector<FloatingText> &texts, float time)
{
    for (Coin &c : coins)
    {
        if (c.collected) continue;
        c.position.y = c.basePosition.y + sinf(time * 4.5f + c.phase) * 4.0f;

        if (CheckCollisionCircleRec(c.position, coinRadius, player.rect))
        {
            c.collected = true;
            score++;
            SpawnParticles(particles, c.position, GOLD, 12, 160.0f);
            SpawnFloatingText(texts, {c.position.x - 10, c.position.y - 16}, "+1", GOLD);
        }
    }
}

void DamagePlayer(Player &player, std::vector<Particle> &particles, std::vector<FloatingText> &texts, float &shakeTimer)
{
    if (player.invincibleTimer > 0) return;

    player.lives--;
    player.invincibleTimer = 1.5f;
    player.velocityY = -420.0f;
    shakeTimer = 0.25f;
    SpawnParticles(particles, {player.rect.x + player.rect.width / 2, player.rect.y + player.rect.height / 2}, RED, 14, 180.0f);
    SpawnFloatingText(texts, {player.rect.x, player.rect.y - 12}, "-1 LIFE", RED);
}

void UpdateEnemies(std::vector<Enemy> &enemies, Player &player, int &stomps,
                   std::vector<Particle> &particles, std::vector<FloatingText> &texts,
                   float &shakeTimer, float dt)
{
    for (Enemy &e : enemies)
    {
        if (!e.alive) continue;

        e.rect.x += e.speed * dt;
        if (e.rect.x < e.leftLimit)
        {
            e.rect.x = e.leftLimit;
            e.speed = -e.speed;
        }
        else if (e.rect.x + e.rect.width > e.rightLimit)
        {
            e.rect.x = e.rightLimit - e.rect.width;
            e.speed = -e.speed;
        }

        if (CheckCollisionRecs(player.rect, e.rect))
        {
            bool stomp = player.velocityY >= 0 && player.previousBottom <= e.rect.y + 12;
            if (stomp)
            {
                e.alive = false;
                player.velocityY = -470.0f;
                player.jumpsLeft = 1;
                stomps++;
                shakeTimer = 0.12f;
                SpawnParticles(particles, {e.rect.x + e.rect.width / 2, e.rect.y + e.rect.height / 2}, PURPLE, 16, 190.0f);
                SpawnFloatingText(texts, {e.rect.x, e.rect.y - 14}, "STOMP!", WHITE);
            }
            else
            {
                DamagePlayer(player, particles, texts, shakeTimer);
            }
        }
    }
}

void UpdateSpikes(const std::vector<Spike> &spikes, Player &player,
                  std::vector<Particle> &particles, std::vector<FloatingText> &texts, float &shakeTimer)
{
    for (const Spike &s : spikes)
    {
        if (CheckCollisionRecs(player.rect, s.rect))
        {
            DamagePlayer(player, particles, texts, shakeTimer);
        }
    }
}

void UpdateParticlesAndTexts(std::vector<Particle> &particles, std::vector<FloatingText> &texts, float dt)
{
    for (int i = (int)particles.size() - 1; i >= 0; i--)
    {
        particles[i].pos.x += particles[i].vel.x * dt;
        particles[i].pos.y += particles[i].vel.y * dt;
        particles[i].vel.y += 400.0f * dt;
        particles[i].life -= dt;
        if (particles[i].life <= 0) particles.erase(particles.begin() + i);
    }

    for (int i = (int)texts.size() - 1; i >= 0; i--)
    {
        texts[i].pos.y -= 35.0f * dt;
        texts[i].life -= dt;
        if (texts[i].life <= 0) texts.erase(texts.begin() + i);
    }
}

void FollowPlayer(Camera2D &camera, const Player &player, float shakeTimer)
{
    float targetX = player.rect.x + player.rect.width / 2.0f;
    float halfScreen = screenWidth / 2.0f;

    if (targetX < halfScreen) targetX = halfScreen;
    if (targetX > levelWidth - halfScreen) targetX = levelWidth - halfScreen;

    float shakeX = 0.0f;
    float shakeY = 0.0f;
    if (shakeTimer > 0)
    {
        shakeX = (float)GetRandomValue(-6, 6);
        shakeY = (float)GetRandomValue(-6, 6);
    }

    camera.target = { targetX + shakeX, screenHeight / 2.0f + shakeY };
}

// ---------- Drawing ----------
void DrawSprite(Texture2D tex, Rectangle dest, bool facingRight, Color tint)
{
    Rectangle source = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
    if (!facingRight) source.width = -source.width;
    DrawTexturePro(tex, source, dest, Vector2{ 0.0f, 0.0f }, 0.0f, tint);
}

void DrawBackground(const Camera2D &camera, const std::vector<Cloud> &clouds)
{
    // Distant hills (parallax)
    float camOffset = camera.target.x - screenWidth / 2.0f;
    for (int i = 0; i < 8; i++)
    {
        float hx = i * 480.0f - camOffset * 0.25f;
        DrawCircle((int)hx + 160, 560, 220, Color{110, 190, 130, 255});
        DrawCircle((int)hx + 380, 580, 180, Color{95, 175, 115, 255});
    }

    // Drifting clouds
    for (const Cloud &c : clouds)
    {
        float cx = c.x - camOffset * 0.15f;
        DrawCircle((int)cx, (int)c.y, 26 * c.scale, Fade(WHITE, 0.85f));
        DrawCircle((int)(cx + 22 * c.scale), (int)(c.y - 8 * c.scale), 30 * c.scale, Fade(WHITE, 0.85f));
        DrawCircle((int)(cx + 46 * c.scale), (int)c.y, 24 * c.scale, Fade(WHITE, 0.85f));
    }
}

void DrawWorld(const std::vector<Platform> &platforms,
               const std::vector<Coin> &coins,
               const std::vector<Enemy> &enemies,
               const std::vector<Spike> &spikes,
               const std::vector<Particle> &particles,
               const std::vector<FloatingText> &texts,
               Rectangle goalFlag,
               const Assets &assets)
{
    for (const Platform &plat : platforms)
    {
        Rectangle p = plat.rect;
        DrawRectangleRec(p, plat.moving ? DARKGRAY : BROWN);
        DrawRectangle((int)p.x, (int)p.y, (int)p.width, 6, plat.moving ? GOLD : GREEN);
    }

    for (const Spike &s : spikes)
    {
        int count = (int)(s.rect.width / 15.0f);
        for (int i = 0; i < count; i++)
        {
            float sx = s.rect.x + i * 15.0f;
            DrawTriangle(
                {sx, s.rect.y + s.rect.height},
                {sx + 15.0f, s.rect.y + s.rect.height},
                {sx + 7.5f, s.rect.y},
                RED
            );
        }
    }

    for (const Coin &c : coins)
    {
        if (!c.collected)
        {
            Rectangle dest = { c.position.x - coinRadius,
                               c.position.y - coinRadius,
                               coinRadius * 2, coinRadius * 2 };
            DrawSprite(assets.coin, dest, true, WHITE);
        }
    }

    for (const Enemy &e : enemies)
    {
        if (e.alive)
        {
            DrawSprite(assets.enemy, e.rect, e.speed > 0, WHITE);
        }
    }

    // Goal Flag
    DrawSprite(assets.flag, goalFlag, true, WHITE);

    // Particles
    for (const Particle &p : particles)
    {
        float alpha = p.life / p.maxLife;
        DrawRectangle((int)p.pos.x, (int)p.pos.y, (int)p.size, (int)p.size, Fade(p.color, alpha));
    }

    // Floating Texts
    for (const FloatingText &ft : texts)
    {
        float alpha = ft.life / ft.maxLife;
        DrawText(ft.text, (int)ft.pos.x, (int)ft.pos.y, 18, Fade(ft.color, alpha));
    }
}

void DrawHUD(const Player &player, int score, int totalCoins, int stomps, float elapsedTime, const Assets &assets)
{
    DrawRectangle(12, 12, 260, 96, Fade(BLACK, 0.35f));

    for (int i = 0; i < player.lives; i++)
    {
        Rectangle heartDest = { 24.0f + i * 30.0f, 22.0f, 24.0f, 21.0f };
        DrawSprite(assets.heart, heartDest, true, WHITE);
    }

    DrawText(TextFormat("Coins: %d / %d", score, totalCoins), 24, 52, 20, GOLD);
    DrawText(TextFormat("Stomps: %d   Time: %.1fs", stomps, elapsedTime), 24, 78, 18, WHITE);
}

// ---------- Main ----------
int main()
{
    InitWindow(screenWidth, screenHeight, "Pixel Quest");
    SetTargetFPS(60);

    Assets assets = LoadAssets();

    std::vector<Platform> platforms;
    std::vector<Coin> coins;
    std::vector<Enemy> enemies;
    std::vector<Spike> spikes;
    std::vector<Particle> particles;
    std::vector<FloatingText> texts;

    std::vector<Cloud> clouds = {
        {120, 90, 12.0f, 1.0f},
        {540, 130, 8.0f, 0.8f},
        {980, 75, 15.0f, 1.2f},
        {1450, 115, 10.0f, 0.9f},
        {1920, 85, 14.0f, 1.1f},
        {2400, 125, 9.0f, 1.0f}
    };

    Player player;
    int score = 0;
    int stomps = 0;
    float elapsedTime = 0.0f;
    float shakeTimer = 0.0f;
    Rectangle goalFlag = { 2880, 460, 64, 80 };

    ResetLevel(player, platforms, coins, enemies, spikes, particles, texts, score, stomps, elapsedTime);

    Camera2D camera = {};
    camera.offset = { screenWidth / 2.0f, screenHeight / 2.0f };
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;

    GameState state = STATE_TITLE;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;

        for (Cloud &c : clouds)
        {
            c.x += c.speed * dt;
            if (c.x > levelWidth + 100) c.x = -100;
        }

        if (state == STATE_TITLE)
        {
            FollowPlayer(camera, player, 0.0f);
            if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER))
            {
                state = STATE_PLAYING;
            }
        }
        else if (state == STATE_PLAYING)
        {
            elapsedTime += dt;
            if (shakeTimer > 0) shakeTimer -= dt;

            UpdatePlatforms(platforms, dt);
            UpdatePlayer(player, platforms, particles, dt);
            UpdateCoins(coins, player, score, particles, texts, elapsedTime);
            UpdateEnemies(enemies, player, stomps, particles, texts, shakeTimer, dt);
            UpdateSpikes(spikes, player, particles, texts, shakeTimer);
            UpdateParticlesAndTexts(particles, texts, dt);
            FollowPlayer(camera, player, shakeTimer);

            if (player.lives <= 0)
            {
                state = STATE_GAME_OVER;
            }
            else if (CheckCollisionRecs(player.rect, goalFlag))
            {
                state = STATE_WIN;
            }
        }
        else if (state == STATE_WIN || state == STATE_GAME_OVER)
        {
            UpdateParticlesAndTexts(particles, texts, dt);
            if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER))
            {
                ResetLevel(player, platforms, coins, enemies, spikes, particles, texts, score, stomps, elapsedTime);
                state = STATE_PLAYING;
            }
        }

        BeginDrawing();
        ClearBackground(SKYBLUE);

        DrawBackground(camera, clouds);

        BeginMode2D(camera);
            DrawWorld(platforms, coins, enemies, spikes, particles, texts, goalFlag, assets);

            // Player with squash/stretch anchored at feet
            float drawW = player.rect.width * player.squashX;
            float drawH = player.rect.height * player.squashY;
            Rectangle playerDest = {
                player.rect.x + (player.rect.width - drawW) / 2.0f,
                player.rect.y + (player.rect.height - drawH),
                drawW,
                drawH
            };
            Color tint = (player.invincibleTimer > 0) ? Fade(WHITE, 0.45f) : WHITE;
            DrawSprite(assets.player, playerDest, player.facingRight, tint);
        EndMode2D();

        if (state == STATE_TITLE)
        {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.45f));
            DrawText("PIXEL QUEST", 310, 180, 60, GOLD);
            DrawText("Move: A/D or Arrows   |   Jump & Double Jump: Space / W / Up", 170, 270, 20, WHITE);
            DrawText("Stomp enemies, dodge spikes, reach the green flag!", 230, 305, 20, LIGHTGRAY);
            DrawText("Press SPACE or ENTER to Start", 315, 380, 24, GREEN);
        }
        else
        {
            DrawHUD(player, score, (int)coins.size(), stomps, elapsedTime, assets);

            if (state == STATE_GAME_OVER)
            {
                DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.55f));
                DrawText("GAME OVER", 330, 220, 60, RED);
                DrawText("Press R or ENTER to Try Again", 325, 300, 24, WHITE);
            }
            else if (state == STATE_WIN)
            {
                DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.50f));
                DrawText("LEVEL COMPLETE!", 260, 190, 56, GOLD);
                DrawText(TextFormat("Coins: %d / %d   |   Stomps: %d   |   Time: %.1fs",
                                    score, (int)coins.size(), stomps, elapsedTime),
                         220, 270, 24, WHITE);
                if (score == (int)coins.size())
                {
                    DrawText("PERFECT! All coins collected!", 320, 310, 24, GREEN);
                }
                DrawText("Press R or ENTER to Play Again", 315, 370, 24, LIGHTGRAY);
            }
        }

        EndDrawing();
    }

    UnloadAssets(assets);
    CloseWindow();
    return 0;
}
