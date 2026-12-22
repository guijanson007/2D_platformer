#include "core/game.h"

#include <algorithm>
#include <chrono>
#include <format>
#include "core/components.h"

namespace Game
{
    Game::Game(IPlatform &platform) : mPlatform(&platform), mMap(SCREEN_HEIGHT, TILE_SIZE), mRng(std::random_device{}())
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

    void Game::start()
    {
        using Clock = std::chrono::steady_clock;
        auto previous = Clock::now();

        while (mRunning)
        {
            Event event;
            while ((event = mPlatform->pollEvent()).type != EventType::NoEvent)
            {
                handleEvent(event);
            }

            if (!mRunning)
            {
                break;
            }

            constexpr float MAX_DELTA_TIME = 0.05f;
            const auto current = Clock::now();
            const float rawDeltaTime = std::chrono::duration<float>(current - previous).count();
            const float deltaTime = std::min(rawDeltaTime, MAX_DELTA_TIME);
            previous = current;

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
            case EventType::KeyUp:
            {
                const auto &keyData = std::get<KeyEventData>(event.payload);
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

    void Game::pollInput()
    {
        mInputState.left = mPlatform->isKeyPressed(KeyInput::Left);
        mInputState.right = mPlatform->isKeyPressed(KeyInput::Right);
        mInputState.jump = mPlatform->isKeyPressed(KeyInput::Jump);
        mInputState.shoot = mPlatform->isKeyPressed(KeyInput::Shoot);
    }

    void Game::spawnBullet(const BulletSpawnRequest &req)
    {
        Bullet bullet{};
        bullet.behaviour.data.state = BulletState::moving;
        bullet.body.direction = req.direction;
        bullet.body.collider = RectF(0.0f, 0.0f, mBulletSize, mBulletSize);
        bullet.body.maxSpeedX = 1000.0f;
        bullet.animations = mAnimations.bulletAnims;
        bullet.sprite.currentAnimation = AnimationIndex::BulletMoving;

        constexpr int yVariation = 60;
        std::uniform_int_distribution<int> dist(0, yVariation - 1);
        const float yVelocity = static_cast<float>(dist(mRng)) - (yVariation / 2.0f);
        bullet.body.velocity = glm::vec2(req.velocity.x, yVelocity);

        constexpr float left = 4.0f;
        constexpr float right = 24.0f;
        const float t = (req.direction.x + 1.0f) / 2.0f;
        const float xOffset = left + (right * t);
        bullet.body.position = glm::vec2(req.position.x + xOffset, req.position.y + (TILE_SIZE / 2.0f) + 1.0f);

        bullet.sprite.texture = TextureId::Bullet;

        // Reuse an inactive slot if available
        for (Bullet &existing: mGameState.bullets)
        {
            if (existing.behaviour.data.state == BulletState::inactive)
            {
                existing = bullet;
                mPlatform->audio().playSound(SoundId::Shoot);
                return;
            }
        }

        mGameState.bullets.push_back(bullet);
        mPlatform->audio().playSound(SoundId::Shoot);
    }

    void Game::iterate(float deltaTime)
    {
        pollInput();
        UpdateContext ctx{mInputState, mPendingBullets};

        // Update player
        Player &player = mGameState.player;
        player.update(deltaTime, ctx);

        // Update enemies
        for (Enemy &enemy: mGameState.enemies)
        {
            enemy.update(deltaTime, ctx);

            if (enemy.behaviour.data.state == EnemyState::dead)
            {
                enemy.body.velocity.x = 0.0f;

                const int animIdx = static_cast<int>(enemy.sprite.currentAnimation);
                if (animIdx >= 0 && static_cast<size_t>(animIdx) < enemy.animations.size() &&
                    enemy.animations[animIdx].isDone())
                {
                    enemy.sprite.currentAnimation = AnimationIndex::None;
                    enemy.sprite.spriteFrame = 18;
                }
            }
        }

        // Update active bullets
        for (Bullet &bullet: mGameState.bullets)
        {
            if (bullet.behaviour.data.state == BulletState::inactive)
            {
                continue;
            }

            bullet.update(deltaTime, ctx);

            if (bullet.behaviour.data.state == BulletState::moving)
            {
                const float relX = bullet.body.position.x - mGameState.mapViewPort.x;
                const float relY = bullet.body.position.y - mGameState.mapViewPort.y;
                if (relX < 0.0f || relX > mGameState.mapViewPort.w || relY < 0.0f || relY > mGameState.mapViewPort.h)
                {
                    bullet.behaviour.data.state = BulletState::inactive;
                }
            }
            else if (bullet.behaviour.data.state == BulletState::colliding)
            {
                const int animIdx = static_cast<int>(bullet.sprite.currentAnimation);
                if (animIdx >= 0 && static_cast<size_t>(animIdx) < bullet.animations.size() &&
                    bullet.animations[animIdx].isDone())
                {
                    bullet.behaviour.data.state = BulletState::inactive;
                }
            }
        }

        // Drain side-effect queues
        for (const BulletSpawnRequest &req: mPendingBullets)
        {
            spawnBullet(req);
        }
        mPendingBullets.clear();

        resolveCollisions();

        // Viewport and parallax
        mGameState.mapViewPort.x = player.body.position.x + (SPRITE_SIZE / 2.0f) - (mGameState.mapViewPort.w / 2.0f);
        updateParallax(player.body.velocity.x, mGameState.bg4Scroll, 0.075f, mBg4Size.w, deltaTime);
        updateParallax(player.body.velocity.x, mGameState.bg3Scroll, 0.150f, mBg3Size.w, deltaTime);
        updateParallax(player.body.velocity.x, mGameState.bg2Scroll, 0.3f, mBg2Size.w, deltaTime);

        render();
    }
    void Game::resolveStaticCollision(Body &dynamicBody, const Body &staticBody, const RectF &overlap)
    {
        static_cast<void>(staticBody);

        if (overlap.w < overlap.h)
        {
            if (dynamicBody.velocity.x > 0.0f)
            {
                dynamicBody.position.x -= overlap.w;
            }
            else if (dynamicBody.velocity.x < 0.0f)
            {
                dynamicBody.position.x += overlap.w;
            }
            dynamicBody.velocity.x = 0.0f;
        }
        else
        {
            if (dynamicBody.velocity.y > 0.0f)
            {
                dynamicBody.position.y -= overlap.h;
            }
            else if (dynamicBody.velocity.y < 0.0f)
            {
                dynamicBody.position.y += overlap.h;
            }
            dynamicBody.velocity.y = 0.0f;
        }
    }

    void Game::updateGrounded(Body &body) const
    {
        const float feetY = body.position.y + body.collider.y + body.collider.h;
        const RectF sensor(body.position.x + body.collider.x, feetY - 1.0f, body.collider.w, 2.0f);
        constexpr float GROUND_TOLERANCE = 1.0f;

        bool foundGround = false;
        for (const Tile &tile: mGameState.tiles)
        {
            const RectF tileRect(tile.body.position.x + tile.body.collider.x,
                                 tile.body.position.y + tile.body.collider.y, tile.body.collider.w,
                                 tile.body.collider.h);

            if (RectF::intersect(sensor, tileRect).has_value() && tileRect.y >= feetY - GROUND_TOLERANCE &&
                tileRect.y <= feetY + GROUND_TOLERANCE)
            {
                foundGround = true;
                break;
            }
        }

        body.grounded = foundGround;
    }

    void Game::resolveCollisions()
    {
        const auto worldRect = [](const Body &b)
        { return RectF(b.position.x + b.collider.x, b.position.y + b.collider.y, b.collider.w, b.collider.h); };

        Player &player = mGameState.player;

        // Player vs Tiles
        for (const Tile &tile: mGameState.tiles)
        {
            if (const auto overlap = RectF::intersect(worldRect(player.body), worldRect(tile.body)))
            {
                resolveStaticCollision(player.body, tile.body, *overlap);
            }
        }
        updateGrounded(player.body);

        // Player vs Enemies
        for (const Enemy &enemy: mGameState.enemies)
        {
            if (enemy.behaviour.data.state == EnemyState::dead)
            {
                continue;
            }
            if (RectF::intersect(worldRect(player.body), worldRect(enemy.body)).has_value())
            {
                player.body.velocity = glm::vec2(100.0f, 0.0f) * -player.body.direction.x;
            }
        }

        // Enemies vs Tiles
        for (Enemy &enemy: mGameState.enemies)
        {
            for (const Tile &tile: mGameState.tiles)
            {
                if (const auto overlap = RectF::intersect(worldRect(enemy.body), worldRect(tile.body)))
                {
                    resolveStaticCollision(enemy.body, tile.body, *overlap);
                }
            }
            updateGrounded(enemy.body);
        }

        // Bullets vs Tiles & Enemies
        for (Bullet &bullet: mGameState.bullets)
        {
            if (bullet.behaviour.data.state != BulletState::moving)
            {
                continue;
            }

            const RectF bulletRect = worldRect(bullet.body);

            bool hit = false;
            for (const Tile &tile: mGameState.tiles)
            {
                if (const auto overlap = RectF::intersect(bulletRect, worldRect(tile.body)))
                {
                    mPlatform->audio().playSound(SoundId::ShootHit);
                    resolveStaticCollision(bullet.body, tile.body, *overlap);
                    bullet.body.velocity = glm::vec2(0.0f);
                    bullet.behaviour.data.state = BulletState::colliding;
                    bullet.sprite.texture = TextureId::BulletHit;
                    bullet.sprite.currentAnimation = AnimationIndex::BulletHit;
                    hit = true;
                    break;
                }
            }

            if (hit)
            {
                continue;
            }

            for (Enemy &enemy: mGameState.enemies)
            {
                if (enemy.behaviour.data.state == EnemyState::dead)
                {
                    continue;
                }

                if (const auto overlap = RectF::intersect(bulletRect, worldRect(enemy.body)))
                {
                    enemy.body.direction.x = -bullet.body.direction.x;
                    enemy.sprite.shouldFlash = true;
                    enemy.sprite.flashTimer.reset();
                    enemy.sprite.texture = TextureId::EnemyHit;
                    enemy.sprite.currentAnimation = AnimationIndex::EnemyHit;
                    enemy.behaviour.data.state = EnemyState::damaged;
                    enemy.behaviour.data.damagedTimer.reset();
                    enemy.behaviour.data.healthPoints -= 10;

                    if (enemy.behaviour.data.healthPoints <= 0)
                    {
                        enemy.behaviour.data.state = EnemyState::dead;
                        enemy.sprite.texture = TextureId::EnemyDie;
                        enemy.sprite.currentAnimation = AnimationIndex::EnemyDie;
                    }

                    mPlatform->audio().playSound(SoundId::EnemyHit);

                    resolveStaticCollision(bullet.body, enemy.body, *overlap);
                    bullet.body.velocity = glm::vec2(0.0f);
                    bullet.behaviour.data.state = BulletState::colliding;
                    bullet.sprite.texture = TextureId::BulletHit;
                    bullet.sprite.currentAnimation = AnimationIndex::BulletHit;
                    break;
                }
            }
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

    void Game::render()
    {
        IRenderer &renderer = mPlatform->renderer();
        renderer.clear(Color{.r = 30, .g = 30, .b = 30, .a = 255});

        renderer.drawSprite(SpriteDrawParams{.texture = TextureId::Bg1});
        renderParallax(renderer, TextureId::Bg4, mGameState.bg4Scroll, mBg4Size);
        renderParallax(renderer, TextureId::Bg3, mGameState.bg3Scroll, mBg3Size);
        renderParallax(renderer, TextureId::Bg2, mGameState.bg2Scroll, mBg2Size);

        renderTiles(renderer, mGameState.backgroundTiles);
        renderTiles(renderer, mGameState.tiles);

        for (const Enemy &enemy: mGameState.enemies)
        {
            renderEntity(renderer, enemy.body, enemy.sprite, enemy.animations, static_cast<float>(TILE_SIZE),
                         static_cast<float>(TILE_SIZE));
        }

        renderEntity(renderer, mGameState.player.body, mGameState.player.sprite, mGameState.player.animations,
                     static_cast<float>(TILE_SIZE), static_cast<float>(TILE_SIZE));

        for (const Bullet &bullet: mGameState.bullets)
        {
            if (bullet.behaviour.data.state != BulletState::inactive)
            {
                renderEntity(renderer, bullet.body, bullet.sprite, bullet.animations, bullet.body.collider.w,
                             bullet.body.collider.h);
            }
        }

        renderTiles(renderer, mGameState.foregroundTiles);

        if (mGameState.debugMode)
        {
            const std::string debugText = std::format("State: {}, Bullets: {}, Grounded: {}",
                                                      static_cast<int>(mGameState.player.behaviour.data.state),
                                                      mGameState.bullets.size(), mGameState.player.body.grounded);
            renderer.drawDebugText(5.0f, 5.0f, debugText, Color{.r = 255, .g = 255, .b = 255, .a = 255});
        }

        renderer.present();
    }

    void Game::renderParallax(IRenderer &renderer, TextureId texture, float scrollPos, SizeF texSize)
    {
        const RectF dst{scrollPos, 30.0f, texSize.w * 2.0f, texSize.h};
        renderer.drawTiled(texture, dst);
    }

    void Game::renderTiles(IRenderer &renderer, std::span<const Tile> tiles) const
    {
        for (const Tile &tile: tiles)
        {
            const SizeF texSize = renderer.getTextureSize(tile.sprite.texture);
            const RectF dst{tile.body.position.x - mGameState.mapViewPort.x,
                            tile.body.position.y - mGameState.mapViewPort.y, texSize.w, texSize.h};
            renderer.drawSprite(SpriteDrawParams{.texture = tile.sprite.texture, .dst = dst});
        }
    }

    void Game::renderEntity(IRenderer &renderer, const Body &body, const Sprite &sprite, const AnimationSet &animations,
                            float width, float height) const
    {
        const int animIdx = static_cast<int>(sprite.currentAnimation);
        const int frameIndex = (animIdx >= 0 && static_cast<size_t>(animIdx) < animations.size())
                                       ? animations[animIdx].currentFrame()
                                       : std::max(0, sprite.spriteFrame - 1);
        const float srcX = static_cast<float>(frameIndex) * width;

        SpriteDrawParams params{.texture = sprite.texture,
                                .src = RectF{srcX, 0.0f, width, height},
                                .dst = RectF{body.position.x - mGameState.mapViewPort.x,
                                             body.position.y - mGameState.mapViewPort.y, width, height},
                                .flipX = (body.direction.x < 0.0f),
                                .colorMod = sprite.shouldFlash
                                                    ? std::optional<ColorMod>{ColorMod{.r = 2.5f, .g = 1.0f, .b = 1.0f}}
                                                    : std::nullopt};
        renderer.drawSprite(params);

        if (mGameState.debugMode)
        {
            const RectF hitbox{body.position.x + body.collider.x - mGameState.mapViewPort.x,
                               body.position.y + body.collider.y - mGameState.mapViewPort.y, body.collider.w,
                               body.collider.h};
            renderer.drawFilledRect(hitbox, Color{.r = 255, .g = 0, .b = 0, .a = 150});
        }
    }
} // namespace Game
