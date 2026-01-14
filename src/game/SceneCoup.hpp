#pragma once
#include "game/GameState.hpp"
#include "game/Scene.hpp"

#include "core/Types.hpp"
#include "engine/vulkan/Texture2D.hpp"

#include <array>

struct Window;
struct Renderer2D;
struct VulkanContext;

struct Rect {
  float x = 0, y = 0, w = 0, h = 0;
};

struct Particle {
  float x, y;
  float vx, vy;
  float life;
  float scale;
  float r, g, b;
};

struct BloodSplash {
  float x, y;
  float scale;
  float frameTime;
  int currentFrame;
  bool active;
};

struct SceneCoup final : Scene {
  void init(VulkanContext &vk) override;
  void shutdown(VulkanContext &vk) override;

  void update(Window &win, float dt) override;
  void render(Renderer2D &r2d, VulkanContext &vk, uint32_t fbW,
              uint32_t fbH) override;

private:
  static bool texReady(const Texture2D &t);
  static bool hit(const Rect &r, float mx, float my);

  void resetGame(uint32_t seed);
  void fastForwardToLocal(int maxSteps);

  void updateUiLayout(float fbW, float fbH);
  void updatePlayerHitboxes(float fbW, float fbH);

  void clampSelectedCard();

  const Texture2D &texForCard(CardType t) const;

private:
  GameState m_state{};

  Texture2D m_table{};
  Texture2D m_cardBack{};
  Texture2D m_placeholder{};
  Texture2D m_whiteTex{};
  Texture2D m_button{};
  Texture2D m_coinTex{};
  std::array<Texture2D, 4> m_hourglassTex{};
  float m_hourglassFrameTime = 0.0f;
  int m_hourglassFrame = 0;
  std::array<Texture2D, (size_t)CardType::COUNT> m_roleTex{};

  Texture2D m_btnIncomeTex{};
  Texture2D m_btnForeignAidTex{};
  Texture2D m_btnCoupTex{};

  Texture2D m_btnTaxTex{};
  Texture2D m_btnAssassinateTex{};
  Texture2D m_btnStealTex{};
  Texture2D m_btnExchangeTex{};

  Texture2D m_btnBlockDukeTex{};
  Texture2D m_btnBlockContessaTex{};
  Texture2D m_btnBlockCaptainTex{};
  Texture2D m_btnBlockAmbassadorTex{};

  Texture2D m_btnChallengeTex{};
  Texture2D m_btnPassTex{};

  Texture2D m_btnGuideTex{};
  Texture2D m_guideTex{};

  Rect m_btnGuide{};
  bool m_hoverGuide = false;
  bool m_showGuide = false;

  Texture2D m_winTex{};
  Texture2D m_loseTex{};

  int m_selectedCard = 0;

  bool m_autoSkipBots = true;

  bool m_prev1 = false, m_prev2 = false, m_prev3 = false, m_prev4 = false;
  bool m_prev5 = false, m_prev6 = false, m_prev7 = false, m_prevC = false;
  bool m_prevP = false, m_prevB = false;
  bool m_prevSpace = false, m_prevR = false, m_prevF = false, m_prevT = false;
  float m_repeatTimerL = 0.0f;
  float m_repeatTimerR = 0.0f;
  float m_repeatDelay = 0.12f;

  float m_mouseX = 0.0f;
  float m_mouseY = 0.0f;

  Rect m_btnAuto{}, m_btnIncome{}, m_btnAid{}, m_btnCoup{};
  Rect m_btnTax{}, m_btnAssassinate{}, m_btnSteal{}, m_btnExchange{};
  bool m_hoverAuto = false, m_hoverIncome = false, m_hoverAid = false,
       m_hoverCoup = false;
  bool m_hoverTax = false, m_hoverAssassinate = false, m_hoverSteal = false,
       m_hoverExchange = false;

  Rect m_btnBlockDuke{}, m_btnBlockContessa{}, m_btnBlockCaptain{},
      m_btnBlockAmbassador{};
  bool m_hoverBlockDuke = false, m_hoverBlockContessa = false;
  bool m_hoverBlockCaptain = false, m_hoverBlockAmbassador = false;

  Rect m_btnChallenge{}, m_btnPass{};
  bool m_hoverChallenge = false, m_hoverPass = false;

  std::vector<Particle> m_particles;
  void emitParticles(float x, float y, int count);
  void updateParticles(float dt);
  void renderParticles(Renderer2D &r2d);

  int m_lastCoinCounts[4] = {0, 0, 0, 0};

  std::array<Texture2D, 4> m_bloodTex{};
  std::vector<BloodSplash> m_bloodSplashes;
  void emitBloodSplash(float x, float y, float scale);
  void emitBloodParticles(float x, float y, int count);
  void updateBloodSplashes(float dt);
  void renderBloodSplashes(Renderer2D &r2d);

  struct SwordSlash {
    bool active = false;
    float timer = 0.0f;
    float duration = 0.25f;
    float startX, startY;
    float endX, endY;
    float angle;
  } m_swordAnim;

  Texture2D m_swordTex;
  void triggerSwordSlash();
  void renderSword(Renderer2D &r2d);

  int m_lastAliveCards[4] = {2, 2, 2, 2};
  ActionType m_lastPendingAction = ActionType::Income;

  std::array<Rect, 4> m_playerBox{};
  std::array<bool, 4> m_hoverPlayer{};

  bool m_targetMode = false;
  ActionType m_pendingTargetAction = ActionType::Income;

  bool m_revealCardWaiting = false;

  float m_actionWindowTimer = 0.0f;
  float m_actionWindowLimit = 10.0f;
  bool m_actionWindowActive = false;
  Phase m_lastPhase = Phase::TurnStart;

  std::array<CardType, 4> m_exchangeCards{};
  std::array<bool, 4> m_exchangeSelected{};
  int m_exchangeSelectedCount = 0;

  Rect m_historyRect{};
  float m_historyScroll = 0.0f;
};
