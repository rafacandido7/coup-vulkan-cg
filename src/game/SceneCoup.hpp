#pragma once
#include "game/Scene.hpp"
#include "game/GameState.hpp"

#include "engine/vulkan/Texture2D.hpp"
#include "core/Types.hpp"

#include <array>

struct Window;
struct Renderer2D;
struct VulkanContext;

struct Rect
{
  float x = 0, y = 0, w = 0, h = 0;
};

struct Particle
{
  float x, y;
  float vx, vy;
  float life;     // tempo restante em segundos
  float scale;
  float r, g, b;
};

struct BloodSplash
{
  float x, y;           // posição central
  float scale;          // tamanho do splash
  float frameTime;      // tempo acumulado
  int currentFrame;     // frame atual (0-3)
  bool active;          // se está ativo
};

struct SceneCoup final : Scene
{
  void init(VulkanContext &vk) override;
  void shutdown(VulkanContext &vk) override;

  void update(Window &win, float dt) override;
  void render(Renderer2D &r2d, VulkanContext &vk, uint32_t fbW, uint32_t fbH) override;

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
  Texture2D m_whiteTex{};  // textura branca 1x1 para retângulos coloridos
  Texture2D m_button{};
  Texture2D m_coinTex{};
  std::array<Texture2D, 4> m_hourglassTex{}; // hourglass-1.png a hourglass-4.png
  float m_hourglassFrameTime = 0.0f;
  int m_hourglassFrame = 0;
  std::array<Texture2D, (size_t)CardType::COUNT> m_roleTex{};

  // Texturas de ações gerais
  Texture2D m_btnIncomeTex{};
  Texture2D m_btnForeignAidTex{};
  Texture2D m_btnCoupTex{};

  // Texturas de ações de personagens
  Texture2D m_btnTaxTex{};
  Texture2D m_btnAssassinateTex{};
  Texture2D m_btnStealTex{};
  Texture2D m_btnExchangeTex{};

  // Texturas de bloqueio (reusar as dos personagens)
  Texture2D m_btnBlockDukeTex{};
  Texture2D m_btnBlockContessaTex{};
  Texture2D m_btnBlockCaptainTex{};
  Texture2D m_btnBlockAmbassadorTex{};

  // Texturas de decisão
  Texture2D m_btnChallengeTex{};
  Texture2D m_btnPassTex{};

  // Texturas de fim de jogo
  Texture2D m_winTex{};
  Texture2D m_loseTex{};

  int m_selectedCard = 0;

  bool m_autoSkipBots = true;

  // teclado
  bool m_prev1 = false, m_prev2 = false, m_prev3 = false, m_prev4 = false;
  bool m_prev5 = false, m_prev6 = false, m_prev7 = false, m_prevC = false;
  bool m_prevP = false, m_prevB = false;
  bool m_prevSpace = false, m_prevR = false, m_prevF = false, m_prevT = false;
  float m_repeatTimerL = 0.0f;
  float m_repeatTimerR = 0.0f;
  float m_repeatDelay = 0.12f;

  // Mouse Cache (for render effects)
  float m_mouseX = 0.0f;
  float m_mouseY = 0.0f;

  // botões de ações
  Rect m_btnAuto{}, m_btnIncome{}, m_btnAid{}, m_btnCoup{};
  Rect m_btnTax{}, m_btnAssassinate{}, m_btnSteal{}, m_btnExchange{};
  bool m_hoverAuto = false, m_hoverIncome = false, m_hoverAid = false, m_hoverCoup = false;
  bool m_hoverTax = false, m_hoverAssassinate = false, m_hoverSteal = false, m_hoverExchange = false;

  // botões de bloqueio
  Rect m_btnBlockDuke{}, m_btnBlockContessa{}, m_btnBlockCaptain{}, m_btnBlockAmbassador{};
  bool m_hoverBlockDuke = false, m_hoverBlockContessa = false;
  bool m_hoverBlockCaptain = false, m_hoverBlockAmbassador = false;

  // botões de reação
  Rect m_btnChallenge{}, m_btnPass{};
  bool m_hoverChallenge = false, m_hoverPass = false;

  // Sistema de Partículas (moedas)
  std::vector<Particle> m_particles;
  void emitParticles(float x, float y, int count);
  void updateParticles(float dt);
  void renderParticles(Renderer2D &r2d);
  
  // Rastreamento para disparar emissão de moedas
  int m_lastCoinCounts[4] = {0,0,0,0};

  // Sistema de Sangue (assassinato)
  std::array<Texture2D, 4> m_bloodTex{}; // Para futuras texturas blood-1.png a blood-4.png
  std::vector<BloodSplash> m_bloodSplashes;
  void emitBloodSplash(float x, float y, float scale);
  void emitBloodParticles(float x, float y, int count);
  void updateBloodSplashes(float dt);
  void renderBloodSplashes(Renderer2D &r2d);

  // Sistema de Espada (Slash Animation)
  struct SwordSlash {
      bool active = false;
      float timer = 0.0f;
      float duration = 0.25f; // Rápido!
      float startX, startY;
      float endX, endY;
      float angle; // Rotação da sprite
  } m_swordAnim;
  
  Texture2D m_swordTex;
  void triggerSwordSlash(); 
  void renderSword(Renderer2D &r2d);

  // Rastreamento para detectar assassinato
  int m_lastAliveCards[4] = {2,2,2,2};  // cartas vivas por jogador
  ActionType m_lastPendingAction = ActionType::Income;

  // hitboxes dos players (área das duas cartas)
  std::array<Rect, 4> m_playerBox{};
  std::array<bool, 4> m_hoverPlayer{};

  // modo seleção de alvo (Coup, Assassinate, Steal)
  bool m_targetMode = false;
  ActionType m_pendingTargetAction = ActionType::Income;

  // estado de revelação de carta
  bool m_revealCardWaiting = false;

  // Timer de janela de ação (para contestar/bloquear)
  float m_actionWindowTimer = 0.0f;
  float m_actionWindowLimit = 10.0f; // 10 segundos para reagir
  bool m_actionWindowActive = false;
  Phase m_lastPhase = Phase::TurnStart; // para detectar mudança de fase

  // Exchange UI
  std::array<CardType, 4> m_exchangeCards{};
  std::array<bool, 4> m_exchangeSelected{};
  int m_exchangeSelectedCount = 0;

  // Painel de histórico
  Rect m_historyRect{};
  float m_historyScroll = 0.0f;
};
