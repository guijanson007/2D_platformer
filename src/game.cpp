#include "game.h"
#include "SDL.h"
#include "gameObject.h"
#include "platform.h"
#include <format>
#include <variant>

namespace Game
{
void Game::pushLayer(const std::vector<GameObject> &layer, size_t layerIndex)
{
    if (layerIndex >= mGameState->layers.size())
    {
        throw std::out_of_range("Layer index out of range");
    }
    mGameState->layers[layerIndex] = layer;
}

void Game::start()
{
    // Main game loop
    while (mRunning)
    {
        Event event;
        while ((event = mSDL.pollEvent()).type != EventType::NoEvent)
        {
            handleEvent(event);
        }

        if (mRunning)
        {
            iterate();
        }
    }
}

void Game::handleEvent(const Event &event)
{
    switch (event.type)
    {
        case EventType::Quit:
            mRunning = false;
            break;
        case EventType::WindowResized:
            mSDL.updateWindowSize(event.window.first, event.window.second);
            break;
        case EventType::KeyDown:
        {
            handleKeyInput(event.key.scancode, true, mGameState->player());
            break;
        }
        case EventType::KeyUp:
        {
            handleKeyInput(event.key.scancode, false, mGameState->player());
            if (event.key.scancode == KeyInput::Escape)
            {
                mGameState->debugMode = !mGameState->debugMode;
            }
            else if (event.key.scancode == KeyInput::ToggleFullscreen)
            {
                mSDL.toggleFullscreen();
            }
            break;
        }
        default:
            break;
    }
}

void Game::iterate()
{
    static const Uint64 frequency = SDL_GetPerformanceFrequency();
    static Uint64 previous = SDL_GetPerformanceCounter();

    const Uint64 current = SDL_GetPerformanceCounter();
    const float deltaTime =
        static_cast<float>(current - previous) / static_cast<float>(frequency);
    previous = current;

    // update all objects
    for (auto &layer : mGameState->layers)
    {
        for (GameObject &obj : layer)
        {
            update(obj, deltaTime);
        }
    }

    // update bullets
    for (GameObject &bullet : mGameState->bullets)
    {
        update(bullet, deltaTime);
        if (bullet.currentAnimation != -1)
        {
            bullet.animations[bullet.currentAnimation].step(deltaTime);
        }
    }

    // calculate viewport position
    const GameObject &player = mGameState->player();
    mGameState->mapViewPort.x = player.position.x + SPRITE_SIZE / 2.0f -
                                mGameState->mapViewPort.w / 2.0f;

    // mGameState->mapViewPort.y =
    //     player.position.y + SPRITE_SIZE / 2.0f - mGameState->mapViewPort.h
    //     / 2.0f;

    // perform drawing commands
    // mSDL.draw(deltaTime, player.velocity.x, TILE_SIZE);

    mSDL.setDrawColor(30, 30, 30, 255);
    mSDL.clear();

    // draw background images
    mSDL.drawTexture(TextureId::Bg1);
    mSDL.drawParalaxBackground(TextureId::Bg4, player.velocity.x,
                               mGameState->bg4Scroll, 0.075f, deltaTime);
    mSDL.drawParalaxBackground(TextureId::Bg3, player.velocity.x,
                               mGameState->bg3Scroll, 0.150f, deltaTime);
    mSDL.drawParalaxBackground(TextureId::Bg2, player.velocity.x,
                               mGameState->bg2Scroll, 0.3f, deltaTime);

    // draw background tiles
    mSDL.drawTiles(mGameState->backgroundTiles, mGameState->mapViewPort);

    // draw all objects
    for (auto &layer : mGameState->layers)
    {
        for (GameObject &obj : layer)
        {
            mSDL.drawObject(obj, TILE_SIZE, TILE_SIZE, deltaTime);
        }
    }

    // draw bullets
    for (GameObject &bullet : mGameState->bullets)
    {
        if (std::get_if<BulletData>(&bullet.data)->state !=
            BulletState::inactive)
        {
            mSDL.drawObject(bullet, bullet.collider.w, bullet.collider.h,
                            deltaTime);
        }
    }

    // draw foreground tiles
    mSDL.drawTiles(mGameState->foregroundTiles, mGameState->mapViewPort);

    if (mGameState->debugMode)
    {
        auto *player = std::get_if<PlayerData>(&mGameState->player().data);

        // display some debug info
        mSDL.setDrawColor(255, 255, 255, 255);
        mSDL.renderDebugText(5, 5,
                             std::format("State: {}, Bullets: {}, Grounded: {}",
                                         static_cast<int>(player->state),
                                         mGameState->bullets.size(),
                                         mGameState->player().grounded)
                                 .c_str());
    }

    // always present the renderer at the end of the loop
    mSDL.presentRenderer();
}

void Game::handleKeyInput(KeyInput key, bool keyDown, GameObject &obj)
{
    {
        constexpr float JUMP_FORCE = -200.0f;
        if (auto *player = std::get_if<PlayerData>(&obj.data))
        {
            switch (player->state)
            {
                case PlayerState::idle:
                {
                    if (key == KeyInput::Jump && keyDown && obj.grounded)
                    {
                        // debug
                        // SDL_Log("Idle state: key %d, keyDown %d, grounded
                        // %d", key, keyDown, obj.grounded);
                        player->state = PlayerState::jumping;
                        obj.grounded = false;
                        obj.velocity.y = JUMP_FORCE;
                    }
                    break;
                }
                case PlayerState::running:
                {
                    // debug
                    // SDL_Log("Running state: key %d, keyDown %d, grounded %d",
                    // key,
                    //         keyDown, obj.grounded);
                    if (key == KeyInput::Jump && keyDown && obj.grounded)
                    {
                        player->state = PlayerState::jumping;
                        obj.grounded = false;
                        obj.velocity.y = JUMP_FORCE;
                    }
                    break;
                }
            }
        }
    }
}

void Game::update(GameObject &obj, float deltaTime)
{
    {
        // update the animation
        if (obj.currentAnimation != -1)
        {
            obj.animations[obj.currentAnimation].step(deltaTime);
        }

        // Apply some gravity
        if (obj.dynamic && !obj.grounded)
        {
            obj.velocity += glm::vec2(0, 500) * deltaTime;
        }
        float currentDirection = 0;
        if (auto *player = std::get_if<PlayerData>(&obj.data))
        {
            if (mSDL.isKeyPressed(KeyInput::Left))
            {
                currentDirection += -1;
            }
            if (mSDL.isKeyPressed(KeyInput::Right))
            {
                currentDirection += 1;
            }

            Timer &weaponTimer = player->weaponTimer;
            weaponTimer.step(deltaTime);

            const auto handleShooting =
                [this, &obj, &weaponTimer](TextureId tex, TextureId shootTex,
                                           int animIndex, int shootAnimIndex)
            {
                if (mSDL.isKeyPressed(KeyInput::Shoot))
                {
                    // set shooting tex/animation
                    obj.texture = TextureId::PlayerShoot;
                    obj.currentAnimation = shootAnimIndex;

                    if (weaponTimer.isTimeout())
                    {
                        weaponTimer.reset();

                        // spawn some bullets
                        GameObject bullet;
                        bullet.data = BulletData();
                        bullet.direction = mGameState->player().direction;
                        bullet.texture = TextureId::Bullet;
                        bullet.currentAnimation =
                            mResources->ANIM_BULLET_MOVING;
                        bullet.collider = RectF(
                            0, 0, static_cast<float>(mResources->texBullet->h),
                            static_cast<float>(mResources->texBullet->h));
                        constexpr int yVariation = 60;
                        const float yVelocity =
                            SDL_rand(yVariation) - yVariation / 2.0f;
                        bullet.velocity = glm::vec2(
                            obj.velocity.x + 600.0f * obj.direction, yVelocity);
                        bullet.maxSpeedX = 1000.0f;
                        bullet.animations = mResources->bulletAnims;

                        // adjust bullet start position
                        const float left = 4.0f;
                        const float right = 24.0f;
                        const float t = (obj.direction + 1) /
                                        2.0f; // results in a value of 0..1
                        const float xOffset =
                            left + right * t; // LERP between left and right
                                              // based on direction
                        bullet.position =
                            glm::vec2(obj.position.x + xOffset,
                                      obj.position.y + TILE_SIZE / 2.0f + 1.0f);

                        // look for an inactive bullet to reuse, otherwise add a
                        // new one
                        bool foundInactive{false};
                        for (int i = 0;
                             i < mGameState->bullets.size() && !foundInactive;
                             ++i)
                        {
                            auto *currBulletData = std::get_if<BulletData>(
                                &mGameState->bullets[i].data);
                            if (currBulletData->state == BulletState::inactive)
                            {
                                mGameState->bullets[i] = bullet;
                                foundInactive = true;
                            }
                        }
                        // if no inactive slot was found, push a new bullet
                        if (!foundInactive)
                        {
                            mGameState->bullets.push_back(bullet);
                        }
                        MIX_PlayAudio(mResources->mixer,
                                      mResources->chunkShoot);
                    }
                }
                else
                {
                    obj.texture = tex;
                    obj.currentAnimation = animIndex;
                }
            };

            switch (auto *player = std::get_if<PlayerData>(&obj.data);
                    player->state)
            {
                case PlayerState::idle:
                {
                    // switching to running state
                    if (currentDirection)
                    {
                        player->state = PlayerState::running;
                    }
                    else
                    {
                        // decelerate
                        if (obj.velocity.x)
                        {
                            const float factor =
                                obj.velocity.x > 0 ? -1.5f : 1.5f;
                            float amount =
                                factor * obj.acceleration.x * deltaTime;
                            if (std::abs(obj.velocity.x) < std::abs(amount))
                            {
                                obj.velocity.x = 0;
                            }
                            else
                            {
                                obj.velocity.x += amount;
                            }
                        }
                    }
                    handleShooting(TextureId::PlayerIdle,
                                   TextureId::PlayerShoot,
                                   mResources->ANIM_PLAYER_IDLE,
                                   mResources->ANIM_PLAYER_SHOOT);
                    break;
                }
                case PlayerState::running:
                {
                    // switching to idle state
                    if (!currentDirection)
                    {
                        player->state = PlayerState::idle;
                    }

                    // moving in opposite direction of velocity, sliding!
                    if (obj.velocity.x * obj.direction < 0 && obj.grounded)
                    {
                        handleShooting(TextureId::PlayerSlide,
                                       TextureId::PlayerSlideShoot,
                                       mResources->ANIM_PLAYER_SLIDE,
                                       mResources->ANIM_PLAYER_SLIDE_SHOOT);
                    }
                    else
                    {
                        handleShooting(TextureId::PlayerRun,
                                       TextureId::PlayerRunShoot,
                                       mResources->ANIM_PLAYER_RUN,
                                       mResources->ANIM_PLAYER_RUN);
                    }
                    break;
                }
                case PlayerState::jumping:
                {
                    handleShooting(TextureId::PlayerRun,
                                   TextureId::PlayerRunShoot,
                                   mResources->ANIM_PLAYER_RUN,
                                   mResources->ANIM_PLAYER_RUN);
                    break;
                }
            }
        }
        else if (auto *bullet = std::get_if<BulletData>(&obj.data))
        {
            switch (bullet->state)
            {
                case BulletState::moving:
                {
                    // clang-format off
                if (obj.position.x - mGameState->mapViewPort.x < 0           ||      // left edge
                    obj.position.x - mGameState->mapViewPort.x > mSDL.getWindow().logW  ||     // right edge
                    obj.position.y - mGameState->mapViewPort.y < 0           ||    // top edge
                    obj.position.y - mGameState->mapViewPort.y > mSDL.getWindow().logH)      // bottom edge
                    // clang-format on
                    {
                        bullet->state = BulletState::inactive;
                    }
                    break;
                }
                case BulletState::colliding:
                {
                    if (obj.animations[obj.currentAnimation].isDone())
                    {
                        bullet->state = BulletState::inactive;
                    }
                    break;
                }
            }
        }

        else if (auto *enemyData = std::get_if<EnemyData>(&obj.data))
        {

            switch (enemyData->state)
            {
                case EnemyState::shambling:
                {
                    glm::vec2 playerDir =
                        mGameState->player().position - obj.position;
                    if (glm::length(playerDir) < 100.0f)
                    {
                        currentDirection = playerDir.x > 0 ? 1 : -1;
                        obj.acceleration = glm::vec2(30, 0);
                    }
                    else
                    {
                        obj.acceleration = glm::vec2(0, 0);
                        obj.velocity.x = 0;
                    }
                    break;
                }
                case EnemyState::damaged:
                {
                    if (enemyData->damagedTimer.step(deltaTime))
                    {
                        enemyData->state = EnemyState::shambling;
                        obj.texture = TextureId::Enemy;
                        obj.currentAnimation = mResources->ANIM_ENEMY;
                    }
                    break;
                }
                case EnemyState::dead:
                {
                    obj.velocity.x = 0;
                    if (obj.currentAnimation != -1 &&
                        obj.animations[obj.currentAnimation].isDone())
                    {
                        // remove animation and set to last frame
                        obj.currentAnimation = -1;
                        obj.spriteFrame = 18;
                    }
                    break;
                }
            }
        }

        if (currentDirection)
        {
            obj.direction = currentDirection;
        }

        // add acceleration to velocity
        obj.velocity += currentDirection * obj.acceleration * deltaTime;
        if (std::abs(obj.velocity.x) > obj.maxSpeedX)
        {
            obj.velocity.x = currentDirection * obj.maxSpeedX;
        }

        // add velocity to position
        obj.position += obj.velocity * deltaTime;

        bool foundGround = false;
        for (auto &layer : mGameState->layers)
        {
            for (GameObject &objB : layer)
            {
                if (&obj != &objB)
                {
                    checkCollision(obj, objB, deltaTime);

                    if (std::holds_alternative<LevelData>(objB.data))
                    {
                        // grounded sensor
                        const float feetY =
                            obj.position.y + obj.collider.y + obj.collider.h;
                        RectF sensor(obj.position.x + obj.collider.x,
                                     feetY - 1.0f, obj.collider.w, 2);
                        RectF rectB(objB.position.x + objB.collider.x,
                                    objB.position.y + objB.collider.y,
                                    objB.collider.w, objB.collider.h);

                        // A wall can overlap the sensor from the side. Only
                        // consider a tile ground when its top surface is at the
                        // player's feet.
                        constexpr float GROUND_TOLERANCE = 1.0f;
                        if (SDL::getRectIntersectionFloat(sensor, rectB)
                                .has_value() &&
                            rectB.y >= feetY - GROUND_TOLERANCE &&
                            rectB.y <= feetY + GROUND_TOLERANCE)
                        {
                            foundGround = true;
                        }
                    }
                }
            }
        }
        if (obj.grounded != foundGround)
        {
            // switching grounded state
            obj.grounded = foundGround;
            auto *player = std::get_if<PlayerData>(&obj.data);
            if (foundGround && (player != nullptr))
            {
                player->state = PlayerState::running;
            }
        }
    }
}

void Game::collisionResponse(const RectF &rectA, const RectF &rectB,
                             RectF &rectC, GameObject &objA, GameObject &objB,
                             float deltaTime)
{
    const auto genericResponse = [&]()
    {
        if (rectC.w < rectC.h)
        {
            // horizontal collision
            if (objA.velocity.x > 0) // going right
            {
                objA.position.x -= rectC.w;
            }
            else if (objA.velocity.x < 0) // going left
            {
                objA.position.x += rectC.w;
            }
            objA.velocity.x = 0;
        }
        else
        {
            // vertical collision
            if (objA.velocity.y > 0) // going down
            {
                objA.position.y -= rectC.h;
            }
            else if (objA.velocity.y < 0) // going up
            {
                objA.position.y += rectC.h;
            }
            objA.velocity.y = 0;
        }
    };

    std::visit(
        overloaded{
            // --- PLAYER COLLISIONS ---
            [&](PlayerData &player, LevelData &level) { genericResponse(); },
            [&](PlayerData &player, EnemyData &enemy)
            {
                if (enemy.state != EnemyState::dead)
                {
                    objA.velocity = glm::vec2(100, 0) * -objA.direction;
                }
            },

            // --- BULLET COLLISIONS ---
            [&](BulletData &bullet, LevelData &level)
            {
                if (bullet.state == BulletState::moving)
                {
                    MIX_PlayAudio(mResources->mixer, mResources->chunkShootHit);

                    genericResponse();
                    objA.velocity *= 0;
                    bullet.state = BulletState::colliding;
                    objA.texture = TextureId::BulletHit;
                    objA.currentAnimation = mResources->ANIM_BULLET_HIT;
                }
            },
            [&](BulletData &bullet, EnemyData &enemy)
            {
                if (bullet.state != BulletState::moving)
                    return;

                bool passThrough = false;
                if (enemy.state != EnemyState::dead)
                {
                    objB.direction = -objA.direction;
                    objB.shouldFlash = true;
                    objB.flashTimer.reset();
                    objB.texture = TextureId::EnemyHit;
                    objB.currentAnimation = mResources->ANIM_ENEMY_HIT;
                    enemy.state = EnemyState::damaged;
                    enemy.healthPoints -= 10;

                    if (enemy.healthPoints <= 0)
                    {
                        enemy.state = EnemyState::dead;
                        objB.texture = TextureId::EnemyDie;
                        objB.currentAnimation = mResources->ANIM_ENEMY_DIE;
                    }
                    MIX_PlayAudio(mResources->mixer, mResources->chunkEnemyHit);
                }
                else
                {
                    passThrough = true;
                }

                if (!passThrough)
                {
                    genericResponse();
                    objA.velocity *= 0;
                    bullet.state = BulletState::colliding;
                    objA.texture = TextureId::BulletHit;
                    objA.currentAnimation = mResources->ANIM_BULLET_HIT;
                }
            },

            // --- ENEMY COLLISIONS ---
            // If objA is an Enemy, and objB is anything (auto)
            [&](EnemyData &enemy, auto &anythingElse) { genericResponse(); },

            // --- FALLBACK ---
            // Catch-all for any combination we explicitly don't care about
            // e.g., Level vs Level, Bullet vs Bullet
            [](auto &unhandledA, auto &unhandledB)
            {
                // Do nothing
            }},
        objA.data, objB.data);
}

void Game::checkCollision(GameObject &a, GameObject &b, float deltaTime)
{
    RectF rectA(a.position.x + a.collider.x, a.position.y + a.collider.y,
                a.collider.w, a.collider.h);
    RectF rectB(b.position.x + b.collider.x, b.position.y + b.collider.y,
                b.collider.w, b.collider.h);

    std::optional<RectF> rectC = SDL::getRectIntersectionFloat(rectA, rectB);

    if (rectC.has_value())
    {
        collisionResponse(rectA, rectB, rectC.value(), a, b, deltaTime);
    }
}
} // namespace Game
