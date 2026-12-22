#include "core/game.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <format>
#include <stdexcept>
#include <variant>

namespace Game
{
    Game::Game(IPlatform &platform) : Game(platform, std::random_device{}()) {}

    Game::Game(IPlatform &platform, std::uint32_t seed)
        : mPlatform(&platform), mMap(SCREEN_HEIGHT, TILE_SIZE), mRng(seed)
    {
        mGameState.initializeViewPort(static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT));
        mMap.loadInto(mGameState, mAnimations);

        IRenderer &renderer = mPlatform->renderer();
        mBulletSize = renderer.getTextureSize(TextureId::Bullet).h;
        mBg2Size = renderer.getTextureSize(TextureId::Bg2);
        mBg3Size = renderer.getTextureSize(TextureId::Bg3);
        mBg4Size = renderer.getTextureSize(TextureId::Bg4);

        mPlatform->audio().playMusic(MusicId::Main, true);
    }

    void Game::pushLayer(const std::vector<GameObject> &layer, size_t layerIndex)
    {
        if (layerIndex >= mGameState.layers.size())
        {
            throw std::out_of_range("Layer index out of range");
        }
        mGameState.layers[layerIndex] = layer;
    }

    void Game::start()
    {
        using Clock = std::chrono::steady_clock;
        auto previous = Clock::now();

        while (mRunning)
        {
            constexpr float MAX_DELTA_TIME = 0.05f;
            const auto current = Clock::now();
            const float rawDeltaTime = std::chrono::duration<float>(current - previous).count();
            previous = current;

            tick(std::min(rawDeltaTime, MAX_DELTA_TIME));
        }
    }

    void Game::tick(float deltaTime)
    {
        Event event;
        while ((event = mPlatform->pollEvent()).type != EventType::NoEvent)
        {
            handleEvent(event);
        }

        if (mRunning)
        {
            iterate(deltaTime);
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
            {
                const auto &resize = std::get<WindowResizeData>(event.payload);
                mPlatform->updateWindowSize(resize.width, resize.height);
                break;
            }
            case EventType::KeyDown:
            {
                const auto &keyData = std::get<KeyEventData>(event.payload);
                handleKeyInput(keyData.key, true, mGameState.player());
                break;
            }
            case EventType::KeyUp:
            {
                const auto &keyData = std::get<KeyEventData>(event.payload);
                handleKeyInput(keyData.key, false, mGameState.player());
                if (keyData.key == KeyInput::Escape)
                {
                    mGameState.debugMode = !mGameState.debugMode;
                }
                else if (keyData.key == KeyInput::ToggleFullscreen)
                {
                    mPlatform->toggleFullscreen();
                }
                break;
            }
            default:
                break;
        }
    }

    void Game::updateParallax(float xVelocity, float &scrollPos, float scrollFactor, float texWidth, float deltaTime)
    {
        scrollPos -= xVelocity * scrollFactor * deltaTime;
        if (texWidth > 0.0f)
        {
            while (scrollPos <= -texWidth)
            {
                scrollPos += texWidth;
            }
            while (scrollPos > 0.0f)
            {
                scrollPos -= texWidth;
            }
        }
    }

    void Game::iterate(float deltaTime)
    {
        // update all objects
        for (auto &layer: mGameState.layers)
        {
            for (GameObject &obj: layer)
            {
                update(obj, deltaTime);
            }
        }

        // update active bullets
        for (GameObject &bullet: mGameState.bullets)
        {
            if (std::get<BulletData>(bullet.data).state != BulletState::inactive)
            {
                update(bullet, deltaTime);
            }
        }

        // calculate viewport position and parallax scroll
        const GameObject &player = mGameState.player();
        mGameState.mapViewPort.x = player.position.x + (SPRITE_SIZE / 2.0f) - (mGameState.mapViewPort.w / 2.0f);

        updateParallax(player.velocity.x, mGameState.bg4Scroll, 0.075f, mBg4Size.w, deltaTime);
        updateParallax(player.velocity.x, mGameState.bg3Scroll, 0.150f, mBg3Size.w, deltaTime);
        updateParallax(player.velocity.x, mGameState.bg2Scroll, 0.3f, mBg2Size.w, deltaTime);

        render();
    }

    void Game::render()
    {
        IRenderer &renderer = mPlatform->renderer();

        renderer.clear(Color{.r = 30, .g = 30, .b = 30, .a = 255});

        // draw background images
        renderer.drawSprite(SpriteDrawParams{.texture = TextureId::Bg1});
        renderParallax(renderer, TextureId::Bg4, mGameState.bg4Scroll, mBg4Size);
        renderParallax(renderer, TextureId::Bg3, mGameState.bg3Scroll, mBg3Size);
        renderParallax(renderer, TextureId::Bg2, mGameState.bg2Scroll, mBg2Size);

        // draw background tiles
        renderTiles(renderer, mGameState.backgroundTiles);

        // draw all objects
        for (const auto &layer: mGameState.layers)
        {
            for (const GameObject &obj: layer)
            {
                renderObject(renderer, obj, static_cast<float>(TILE_SIZE), static_cast<float>(TILE_SIZE));
            }
        }

        // draw bullets
        for (const GameObject &bullet: mGameState.bullets)
        {
            if (std::get_if<BulletData>(&bullet.data)->state != BulletState::inactive)
            {
                renderObject(renderer, bullet, bullet.collider.w, bullet.collider.h);
            }
        }

        // draw foreground tiles
        renderTiles(renderer, mGameState.foregroundTiles);

        if (mGameState.debugMode)
        {
            const auto *player = std::get_if<PlayerData>(&mGameState.player().data);
            const std::string debugText =
                    std::format("State: {}, Bullets: {}, Grounded: {}", static_cast<int>(player->state),
                                mGameState.bullets.size(), mGameState.player().grounded);
            renderer.drawDebugText(5.0f, 5.0f, debugText, Color{.r = 255, .g = 255, .b = 255, .a = 255});
        }

        renderer.present();
    }

    void Game::renderParallax(IRenderer &renderer, TextureId texture, float scrollPos, SizeF texSize)
    {
        const RectF dst{scrollPos, 30.0f, texSize.w * 2.0f, texSize.h};
        renderer.drawTiled(texture, dst);
    }

    void Game::renderTiles(IRenderer &renderer, std::span<const GameObject> tiles) const
    {
        for (const auto &obj: tiles)
        {
            const SizeF texSize = renderer.getTextureSize(obj.texture);
            const RectF dst{obj.position.x - mGameState.mapViewPort.x, obj.position.y - mGameState.mapViewPort.y,
                            texSize.w, texSize.h};
            renderer.drawSprite(SpriteDrawParams{.texture = obj.texture, .dst = dst});
        }
    }

    void Game::renderObject(IRenderer &renderer, const GameObject &obj, float width, float height) const
    {
        const int frameIndex = obj.currentAnimation != -1 ? obj.animations[obj.currentAnimation].currentFrame()
                                                          : (obj.spriteFrame - 1);
        const float srcX = static_cast<float>(frameIndex) * width;

        SpriteDrawParams params{.texture = obj.texture,
                                .src = RectF{srcX, 0.0f, width, height},
                                .dst = RectF{obj.position.x - mGameState.mapViewPort.x,
                                             obj.position.y - mGameState.mapViewPort.y, width, height},
                                .flipX = (obj.direction == -1.0f),
                                .colorMod = obj.shouldFlash
                                                    ? std::optional<ColorMod>{ColorMod{.r = 2.5f, .g = 1.0f, .b = 1.0f}}
                                                    : std::nullopt};
        renderer.drawSprite(params);

        if (mGameState.debugMode)
        {
            const RectF hitbox{obj.position.x + obj.collider.x - mGameState.mapViewPort.x,
                               obj.position.y + obj.collider.y - mGameState.mapViewPort.y, obj.collider.w,
                               obj.collider.h};
            renderer.drawFilledRect(hitbox, Color{.r = 255, .g = 0, .b = 0, .a = 150});
        }
    }

    void Game::handleKeyInput(KeyInput key, bool keyDown, GameObject &obj)
    {
        constexpr float JUMP_FORCE = -200.0f;
        if (auto *player = std::get_if<PlayerData>(&obj.data))
        {
            switch (player->state)
            {
                case PlayerState::idle:
                case PlayerState::running:
                {
                    if (key == KeyInput::Jump && keyDown && obj.grounded)
                    {
                        player->state = PlayerState::jumping;
                        obj.grounded = false;
                        obj.velocity.y = JUMP_FORCE;
                    }
                    break;
                }
                case PlayerState::jumping:
                    break;
            }
        }
    }

    void Game::update(GameObject &obj, float deltaTime)
    {
        if (std::holds_alternative<LevelData>(obj.data))
        {
            return;
        }

        // update flash timer (previously mutated inside renderer)
        if (obj.shouldFlash && obj.flashTimer.step(deltaTime))
        {
            obj.shouldFlash = false;
        }

        // update the animation
        if (obj.currentAnimation != -1)
        {
            obj.animations[obj.currentAnimation].step(deltaTime);
        }

        // Apply gravity
        if (obj.dynamic && !obj.grounded)
        {
            obj.velocity += glm::vec2(0.0f, 500.0f) * deltaTime;
        }

        float currentDirection = 0.0f;
        if (auto *player = std::get_if<PlayerData>(&obj.data))
        {
            if (mPlatform->isKeyPressed(KeyInput::Left))
            {
                currentDirection += -1.0f;
            }
            if (mPlatform->isKeyPressed(KeyInput::Right))
            {
                currentDirection += 1.0f;
            }

            Timer &weaponTimer = player->weaponTimer;
            weaponTimer.step(deltaTime);

            const auto handleShooting =
                    [this, &obj, &weaponTimer](TextureId tex, TextureId shootTex, int animIndex, int shootAnimIndex)
            {
                if (mPlatform->isKeyPressed(KeyInput::Shoot))
                {
                    obj.texture = shootTex;
                    obj.currentAnimation = shootAnimIndex;

                    if (weaponTimer.isTimeout())
                    {
                        weaponTimer.reset();

                        // spawn bullet
                        GameObject bullet;
                        bullet.data = BulletData{};
                        bullet.direction = mGameState.player().direction;
                        bullet.texture = TextureId::Bullet;
                        bullet.currentAnimation = AnimationLibrary::ANIM_BULLET_MOVING;
                        bullet.collider = RectF(0.0f, 0.0f, mBulletSize, mBulletSize);

                        constexpr int yVariation = 60;
                        std::uniform_int_distribution<int> dist(0, yVariation - 1);
                        const float yVelocity = static_cast<float>(dist(mRng)) - (yVariation / 2.0f);
                        bullet.velocity = glm::vec2(obj.velocity.x + (600.0f * obj.direction), yVelocity);
                        bullet.maxSpeedX = 1000.0f;
                        bullet.animations = mAnimations.bulletAnims;

                        // adjust bullet start position
                        constexpr float left = 4.0f;
                        constexpr float right = 24.0f;
                        const float t = (obj.direction + 1.0f) / 2.0f;
                        const float xOffset = left + (right * t);
                        bullet.position =
                                glm::vec2(obj.position.x + xOffset, obj.position.y + (TILE_SIZE / 2.0f) + 1.0f);

                        // reuse an inactive bullet if available
                        bool foundInactive = false;
                        for (size_t i = 0; i < mGameState.bullets.size() && !foundInactive; ++i)
                        {
                            auto *currBulletData = std::get_if<BulletData>(&mGameState.bullets[i].data);
                            if (currBulletData->state == BulletState::inactive)
                            {
                                mGameState.bullets[i] = bullet;
                                foundInactive = true;
                            }
                        }
                        if (!foundInactive)
                        {
                            mGameState.bullets.push_back(bullet);
                        }
                        mPlatform->audio().playSound(SoundId::Shoot);
                    }
                }
                else
                {
                    obj.texture = tex;
                    obj.currentAnimation = animIndex;
                }
            };

            switch (player->state)
            {
                case PlayerState::idle:
                {
                    if (currentDirection != 0.0f)
                    {
                        player->state = PlayerState::running;
                    }
                    else if (obj.velocity.x != 0.0f)
                    {
                        const float factor = obj.velocity.x > 0.0f ? -1.5f : 1.5f;
                        const float amount = factor * obj.acceleration.x * deltaTime;
                        if (std::abs(obj.velocity.x) < std::abs(amount))
                        {
                            obj.velocity.x = 0.0f;
                        }
                        else
                        {
                            obj.velocity.x += amount;
                        }
                    }
                    handleShooting(TextureId::PlayerIdle, TextureId::PlayerShoot, AnimationLibrary::ANIM_PLAYER_IDLE,
                                   AnimationLibrary::ANIM_PLAYER_SHOOT);
                    break;
                }
                case PlayerState::running:
                {
                    if (currentDirection == 0.0f)
                    {
                        player->state = PlayerState::idle;
                    }

                    if (obj.velocity.x * obj.direction < 0.0f && obj.grounded)
                    {
                        handleShooting(TextureId::PlayerSlide, TextureId::PlayerSlideShoot,
                                       AnimationLibrary::ANIM_PLAYER_SLIDE, AnimationLibrary::ANIM_PLAYER_SLIDE_SHOOT);
                    }
                    else
                    {
                        handleShooting(TextureId::PlayerRun, TextureId::PlayerRunShoot,
                                       AnimationLibrary::ANIM_PLAYER_RUN, AnimationLibrary::ANIM_PLAYER_RUN);
                    }
                    break;
                }
                case PlayerState::jumping:
                {
                    handleShooting(TextureId::PlayerRun, TextureId::PlayerRunShoot, AnimationLibrary::ANIM_PLAYER_RUN,
                                   AnimationLibrary::ANIM_PLAYER_RUN);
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
                    if (obj.position.x - mGameState.mapViewPort.x < 0.0f ||
                        obj.position.x - mGameState.mapViewPort.x > mGameState.mapViewPort.w ||
                        obj.position.y - mGameState.mapViewPort.y < 0.0f ||
                        obj.position.y - mGameState.mapViewPort.y > mGameState.mapViewPort.h)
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
                case BulletState::inactive:
                    break;
            }
        }
        else if (auto *enemyData = std::get_if<EnemyData>(&obj.data))
        {
            switch (enemyData->state)
            {
                case EnemyState::shambling:
                {
                    const glm::vec2 playerDir = mGameState.player().position - obj.position;
                    if (glm::length(playerDir) < 100.0f)
                    {
                        currentDirection = playerDir.x > 0.0f ? 1.0f : -1.0f;
                        obj.acceleration = glm::vec2(30.0f, 0.0f);
                    }
                    else
                    {
                        obj.acceleration = glm::vec2(0.0f, 0.0f);
                        obj.velocity.x = 0.0f;
                    }
                    break;
                }
                case EnemyState::damaged:
                {
                    if (enemyData->damagedTimer.step(deltaTime))
                    {
                        enemyData->state = EnemyState::shambling;
                        obj.texture = TextureId::Enemy;
                        obj.currentAnimation = AnimationLibrary::ANIM_ENEMY;
                    }
                    break;
                }
                case EnemyState::dead:
                {
                    obj.velocity.x = 0.0f;
                    if (obj.currentAnimation != -1 && obj.animations[obj.currentAnimation].isDone())
                    {
                        obj.currentAnimation = -1;
                        obj.spriteFrame = 18;
                    }
                    break;
                }
            }
        }

        if (currentDirection != 0.0f)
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
        for (auto &layer: mGameState.layers)
        {
            for (GameObject &objB: layer)
            {
                if (&obj != &objB)
                {
                    checkCollision(obj, objB, deltaTime);

                    if (obj.dynamic && std::holds_alternative<LevelData>(objB.data))
                    {
                        const float feetY = obj.position.y + obj.collider.y + obj.collider.h;
                        const RectF sensor(obj.position.x + obj.collider.x, feetY - 1.0f, obj.collider.w, 2.0f);
                        const RectF rectB(objB.position.x + objB.collider.x, objB.position.y + objB.collider.y,
                                          objB.collider.w, objB.collider.h);

                        constexpr float GROUND_TOLERANCE = 1.0f;
                        if (RectF::intersect(sensor, rectB).has_value() && rectB.y >= feetY - GROUND_TOLERANCE &&
                            rectB.y <= feetY + GROUND_TOLERANCE)
                        {
                            foundGround = true;
                        }
                    }
                }
            }
        }

        if (obj.dynamic && obj.grounded != foundGround)
        {
            obj.grounded = foundGround;
            auto *player = std::get_if<PlayerData>(&obj.data);
            if (foundGround && (player != nullptr))
            {
                player->state = PlayerState::running;
            }
        }
    }

    void Game::collisionResponse(const RectF &rectA, const RectF &rectB, RectF &rectC, GameObject &objA,
                                 GameObject &objB, float deltaTime)
    {
        (void) rectA;
        (void) rectB;
        (void) deltaTime;

        const auto genericResponse = [&]()
        {
            if (rectC.w < rectC.h)
            {
                if (objA.velocity.x > 0.0f)
                {
                    objA.position.x -= rectC.w;
                }
                else if (objA.velocity.x < 0.0f)
                {
                    objA.position.x += rectC.w;
                }
                objA.velocity.x = 0.0f;
            }
            else
            {
                if (objA.velocity.y > 0.0f)
                {
                    objA.position.y -= rectC.h;
                }
                else if (objA.velocity.y < 0.0f)
                {
                    objA.position.y += rectC.h;
                }
                objA.velocity.y = 0.0f;
            }
        };

        std::visit(overloaded{// --- PLAYER COLLISIONS ---
                              [&](PlayerData &, LevelData &) { genericResponse(); },
                              [&](PlayerData &, EnemyData &enemy)
                              {
                                  if (enemy.state != EnemyState::dead)
                                  {
                                      objA.velocity = glm::vec2(100.0f, 0.0f) * -objA.direction;
                                  }
                              },

                              // --- BULLET COLLISIONS ---
                              [&](BulletData &bullet, LevelData &)
                              {
                                  if (bullet.state == BulletState::moving)
                                  {
                                      mPlatform->audio().playSound(SoundId::ShootHit);

                                      genericResponse();
                                      objA.velocity *= 0.0f;
                                      bullet.state = BulletState::colliding;
                                      objA.texture = TextureId::BulletHit;
                                      objA.currentAnimation = AnimationLibrary::ANIM_BULLET_HIT;
                                  }
                              },
                              [&](BulletData &bullet, EnemyData &enemy)
                              {
                                  if (bullet.state != BulletState::moving)
                                  {
                                      return;
                                  }

                                  bool passThrough = false;
                                  if (enemy.state != EnemyState::dead)
                                  {
                                      objB.direction = -objA.direction;
                                      objB.shouldFlash = true;
                                      objB.flashTimer.reset();
                                      objB.texture = TextureId::EnemyHit;
                                      objB.currentAnimation = AnimationLibrary::ANIM_ENEMY_HIT;
                                      enemy.state = EnemyState::damaged;
                                      enemy.healthPoints -= 10;

                                      if (enemy.healthPoints <= 0)
                                      {
                                          enemy.state = EnemyState::dead;
                                          objB.texture = TextureId::EnemyDie;
                                          objB.currentAnimation = AnimationLibrary::ANIM_ENEMY_DIE;
                                      }
                                      mPlatform->audio().playSound(SoundId::EnemyHit);
                                  }
                                  else
                                  {
                                      passThrough = true;
                                  }

                                  if (!passThrough)
                                  {
                                      genericResponse();
                                      objA.velocity *= 0.0f;
                                      bullet.state = BulletState::colliding;
                                      objA.texture = TextureId::BulletHit;
                                      objA.currentAnimation = AnimationLibrary::ANIM_BULLET_HIT;
                                  }
                              },

                              // --- ENEMY COLLISIONS ---
                              [&](EnemyData &, auto &) { genericResponse(); },

                              // --- FALLBACK ---
                              [](auto &, auto &) {}},
                   objA.data, objB.data);
    }

    void Game::checkCollision(GameObject &a, GameObject &b, float deltaTime)
    {
        const RectF rectA(a.position.x + a.collider.x, a.position.y + a.collider.y, a.collider.w, a.collider.h);
        const RectF rectB(b.position.x + b.collider.x, b.position.y + b.collider.y, b.collider.w, b.collider.h);

        std::optional<RectF> rectC = RectF::intersect(rectA, rectB);

        if (rectC.has_value())
        {
            collisionResponse(rectA, rectB, rectC.value(), a, b, deltaTime);
        }
    }
} // namespace Game
