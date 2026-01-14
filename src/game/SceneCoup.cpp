#include "game/SceneCoup.hpp"

#include "core/Log.hpp"
#include "engine/vulkan/Renderer2D.hpp"
#include "engine/vulkan/VulkanContext.hpp"
#include "engine/window/Window.hpp"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <string>

bool SceneCoup::texReady(const Texture2D &t) {
  return t.image != VK_NULL_HANDLE && t.view != VK_NULL_HANDLE &&
         t.sampler != VK_NULL_HANDLE;
}

static const char *rolePath(CardType t) {
  switch (t) {
  case CardType::Duke:
    return "assets/textures/cards/duke.png";
  case CardType::Assassin:
    return "assets/textures/cards/assassin.png";
  case CardType::Captain:
    return "assets/textures/cards/captain.png";
  case CardType::Ambassador:
    return "assets/textures/cards/ambassador.png";
  case CardType::Contessa:
    return "assets/textures/cards/contessa.png";
  default:
    return "assets/textures/cards/placeholder.png";
  }
}

const Texture2D &SceneCoup::texForCard(CardType t) const {
  const size_t idx = (size_t)t;
  if (idx < m_roleTex.size())
    return m_roleTex[idx];
  return m_placeholder;
}

void SceneCoup::clampSelectedCard() {
  if (m_selectedCard < 0)
    m_selectedCard = 0;
  if (m_selectedCard > 1)
    m_selectedCard = 1;
}

bool SceneCoup::hit(const Rect &r, float mx, float my) {
  return mx >= r.x && mx <= (r.x + r.w) && my >= r.y && my <= (r.y + r.h);
}

void SceneCoup::updateUiLayout(float fbW, float fbH) {
  const float W = fbW;
  const float H = fbH;

  const float btnSize = 220.0f;
  const float gap = 1.0f;
  const float rightPad = 30.0f;
  const float bottomPad = 80.0f;

  const float yRow1 = H - bottomPad - btnSize;
  const float yRow2 = yRow1 - gap - btnSize;

  float row1Width = 4.0f * btnSize + 3.0f * gap;
  float xRow1 = W - rightPad - row1Width;

  m_btnTax = {xRow1, yRow1, btnSize, btnSize};
  xRow1 += btnSize + gap;
  m_btnAssassinate = {xRow1, yRow1, btnSize, btnSize};
  xRow1 += btnSize + gap;
  m_btnSteal = {xRow1, yRow1, btnSize, btnSize};
  xRow1 += btnSize + gap;
  m_btnExchange = {xRow1, yRow1, btnSize, btnSize};

  float row2Width = 3.0f * btnSize + 2.0f * gap;

  float xRow2 = W - rightPad - row2Width;

  m_btnIncome = {xRow2, yRow2, btnSize, btnSize};
  xRow2 += btnSize + gap;
  m_btnAid = {xRow2, yRow2, btnSize, btnSize};
  xRow2 += btnSize + gap;
  m_btnCoup = {xRow2, yRow2, btnSize, btnSize};

  const float centerX = W * 0.5f;
  const float centerY = H * 0.5f;
  m_btnChallenge = {centerX - btnSize - gap, centerY - btnSize * 0.5f, btnSize,
                    btnSize};
  m_btnPass = {centerX + gap, centerY - btnSize * 0.5f, btnSize, btnSize};

  float blockX = W - rightPad - btnSize * 2.5f;
  float blockY = H * 0.5f - btnSize * 1.5f;
  m_btnBlockDuke = {blockX, blockY, btnSize, btnSize};
  blockY += btnSize + gap;
  m_btnBlockContessa = {blockX, blockY, btnSize, btnSize};
  blockY += btnSize + gap;
  m_btnBlockCaptain = {blockX, blockY, btnSize, btnSize};
  blockY += btnSize + gap;
  m_btnBlockAmbassador = {blockX, blockY, btnSize, btnSize};

  const float topPad = 18.0f;
  m_btnAuto = {topPad, H - topPad - 46.0f, 140.0f, 46.0f};

  const float guideSize = 160.0f;
  const float leftPad = 18.0f;
  m_btnGuide = {leftPad, leftPad, guideSize, guideSize};

  m_historyRect = {16.0f, H - 400.0f, 320.0f, 180.0f};
}

void SceneCoup::updatePlayerHitboxes(float fbW, float fbH) {
  const float W = fbW;
  const float H = fbH;

  const float cardW = 160.0f;
  const float cardH = 220.0f;
  const float cardGap = 16.0f;
  const float edgePad = 60.0f;

  auto rectFor = [&](int p) -> Rect {
    float x = 0.0f, y = 0.0f;
    const float twoCardsW = 2.0f * cardW + cardGap;

    if (p == 0) {
      x = W * 0.5f - twoCardsW * 0.5f;
      y = edgePad;
    } else if (p == 1) {
      x = W * 0.5f - twoCardsW * 0.5f;
      y = H - edgePad - cardH;
    } else if (p == 2) {
      x = W - edgePad - twoCardsW;
      y = H * 0.5f - cardH * 0.5f;
    } else {
      x = edgePad;
      y = H * 0.5f - cardH * 0.5f;
    }

    const float w = twoCardsW;
    const float h = cardH;
    return {x, y, w, h};
  };

  for (int p = 0; p < 4; ++p) {
    m_playerBox[(size_t)p] = rectFor(p);
  }

  static bool logged = false;
  if (!logged && fbW > 0 && fbH > 0) {
    LOGI("Screen: %.0fx%.0f", fbW, fbH);
    for (int p = 0; p < 4; ++p) {
      const Rect &box = m_playerBox[(size_t)p];
      const char *pos[] = {"Sul", "Norte", "Leste", "Oeste"};
      LOGI("P%d (%s): x=%.0f y=%.0f w=%.0f h=%.0f", p, pos[p], box.x, box.y,
           box.w, box.h);
    }
    logged = true;
  }
}

void SceneCoup::resetGame(uint32_t seed) {
  initNewGame(m_state, 4, seed, 0);

  for (int &c : m_lastCoinCounts)
    c = 2;

  for (size_t i = 0; i < m_state.players.size(); ++i) {
    if (i < 4)
      m_lastCoinCounts[i] = m_state.players[i].coins;
  }

  for (int &c : m_lastAliveCards)
    c = 2;
  for (size_t i = 0; i < m_state.players.size(); ++i) {
    if (i < 4) {
      int alive = 0;
      for (const auto &card : m_state.players[i].cards)
        if (card.alive)
          alive++;
      m_lastAliveCards[i] = alive;
    }
  }
  m_lastPendingAction = ActionType::Income;

  m_bloodSplashes.clear();

  m_selectedCard = 0;
  m_targetMode = false;
  LOGI("SceneCoup resetGame OK - %zu players initialized",
       m_state.players.size());
}

void SceneCoup::fastForwardToLocal(int maxSteps) {
  int steps = 0;
  while (m_state.phase != Phase::GameOver && m_state.current != m_state.local &&
         steps < maxSteps) {
    botPlayTurn(m_state);
    steps++;
  }
}

void SceneCoup::init(VulkanContext &vk) {
  bool ok = true;

  ok &= m_table.loadFromFile(vk, "assets/textures/ui/table.png");
  ok &= m_cardBack.loadFromFile(vk, "assets/textures/cards/back.png");
  ok &= m_placeholder.loadFromFile(vk, "assets/textures/cards/placeholder.png");
  ok &= m_whiteTex.loadFromFile(vk, "assets/textures/ui/white.png");

  bool buttonOk = m_button.loadFromFile(vk, "assets/textures/cards/button.png");
  ok &= buttonOk;
  LOGI("Button texture loaded: %s", buttonOk ? "OK" : "FAIL");

  bool hourglassOk = true;
  hourglassOk &=
      m_hourglassTex[0].loadFromFile(vk, "assets/textures/ui/hourglass-1.png");
  hourglassOk &=
      m_hourglassTex[1].loadFromFile(vk, "assets/textures/ui/hourglass-2.png");
  hourglassOk &=
      m_hourglassTex[2].loadFromFile(vk, "assets/textures/ui/hourglass-3.png");
  hourglassOk &=
      m_hourglassTex[3].loadFromFile(vk, "assets/textures/ui/hourglass-4.png");
  ok &= hourglassOk;
  LOGI("Hourglass textures loaded: %s", hourglassOk ? "OK" : "FAIL");

  bool coinOk = m_coinTex.loadFromFile(vk, "assets/textures/ui/coin.png");
  ok &= coinOk;
  LOGI("Coin texture loaded: %s", coinOk ? "OK" : "FAIL");

  for (size_t i = 0; i < (size_t)CardType::COUNT; ++i) {
    ok &= m_roleTex[i].loadFromFile(vk, rolePath((CardType)i));
  }

  ok &= m_btnIncomeTex.loadFromFile(
      vk, "assets/textures/buttons/buttonIncoming.png");
  ok &= m_btnForeignAidTex.loadFromFile(
      vk, "assets/textures/buttons/buttonForeignAid.png");
  ok &= m_btnCoupTex.loadFromFile(vk, "assets/textures/buttons/buttonCoup.png");
  LOGI("Action buttons loaded");

  ok &= m_btnTaxTex.loadFromFile(vk, "assets/textures/buttons/buttonDuke.png");
  ok &= m_btnAssassinateTex.loadFromFile(
      vk, "assets/textures/buttons/buttonAssassin.png");
  ok &= m_btnStealTex.loadFromFile(vk,
                                   "assets/textures/buttons/buttonCaptain.png");
  ok &= m_btnExchangeTex.loadFromFile(
      vk, "assets/textures/buttons/buttonAmbassador.png");
  LOGI("Character action buttons loaded");

  ok &= m_btnBlockDukeTex.loadFromFile(
      vk, "assets/textures/buttons/buttonDuke.png");
  ok &= m_btnBlockContessaTex.loadFromFile(
      vk, "assets/textures/buttons/buttonContessa.png");
  ok &= m_btnBlockCaptainTex.loadFromFile(
      vk, "assets/textures/buttons/buttonCaptain.png");
  ok &= m_btnBlockAmbassadorTex.loadFromFile(
      vk, "assets/textures/buttons/buttonAmbassador.png");
  LOGI("Block buttons loaded");

  ok &= m_btnChallengeTex.loadFromFile(
      vk, "assets/textures/buttons/buttonChallenge.png");
  ok &= m_btnPassTex.loadFromFile(vk, "assets/textures/buttons/buttonPass.png");
  LOGI("Decision buttons loaded");

  ok &=
      m_btnGuideTex.loadFromFile(vk, "assets/textures/buttons/buttonGuide.png");
  ok &= m_guideTex.loadFromFile(vk, "assets/textures/ui/guide.png");
  LOGI("Guide textures loaded");

  ok &= m_winTex.loadFromFile(vk, "assets/textures/ui/win.png");
  ok &= m_loseTex.loadFromFile(vk, "assets/textures/ui/lose.png");
  LOGI("End game textures loaded");

  ok &= m_bloodTex[0].loadFromFile(vk, "assets/textures/ui/blood-1.png");
  ok &= m_bloodTex[1].loadFromFile(vk, "assets/textures/ui/blood-2.png");
  ok &= m_bloodTex[2].loadFromFile(vk, "assets/textures/ui/blood-3.png");
  ok &= m_bloodTex[3].loadFromFile(vk, "assets/textures/ui/blood-4.png");

  ok &= m_swordTex.loadFromFile(vk, "assets/textures/ui/sword.png");

  LOGI("Juice textures loaded");

  if (!ok) {
    LOGE("Falha ao carregar texturas. Verifique assets/textures/...");
  }

  m_prev1 = m_prev2 = m_prev3 = m_prev4 = false;
  m_prev5 = m_prev6 = m_prev7 = m_prevC = m_prevP = m_prevB = false;
  m_prevSpace = m_prevR = m_prevF = m_prevT = false;
  m_repeatTimerL = 0.0f;
  m_repeatTimerR = 0.0f;
  m_actionWindowTimer = 0.0f;
  m_actionWindowActive = false;
  m_lastPhase = Phase::TurnStart;

  resetGame(0xC0DE1234u);
  LOGI("SceneCoup init OK");
}

void SceneCoup::shutdown(VulkanContext &vk) {
  for (auto &t : m_roleTex)
    t.destroy(vk);
  m_coinTex.destroy(vk);
  for (auto &t : m_hourglassTex)
    t.destroy(vk);
  m_button.destroy(vk);
  m_placeholder.destroy(vk);
  m_whiteTex.destroy(vk);
  m_cardBack.destroy(vk);
  m_table.destroy(vk);

  m_btnIncomeTex.destroy(vk);
  m_btnForeignAidTex.destroy(vk);
  m_btnCoupTex.destroy(vk);
  m_btnTaxTex.destroy(vk);
  m_btnAssassinateTex.destroy(vk);
  m_btnStealTex.destroy(vk);
  m_btnExchangeTex.destroy(vk);

  m_btnBlockDukeTex.destroy(vk);
  m_btnBlockContessaTex.destroy(vk);
  m_btnBlockCaptainTex.destroy(vk);
  m_btnBlockAmbassadorTex.destroy(vk);

  m_btnChallengeTex.destroy(vk);
  m_btnPassTex.destroy(vk);

  m_btnGuideTex.destroy(vk);
  m_guideTex.destroy(vk);

  m_winTex.destroy(vk);
  m_loseTex.destroy(vk);

  for (auto &t : m_bloodTex)
    t.destroy(vk);
  m_swordTex.destroy(vk);

  LOGI("SceneCoup shutdown");
}

void SceneCoup::update(Window &win, float dt) {

  if (m_state.phase != m_lastPhase) {

    if (m_state.phase == Phase::WaitingChallenge ||
        m_state.phase == Phase::WaitingBlock) {

      m_actionWindowTimer = m_actionWindowLimit;
      m_actionWindowActive = true;
      LOGI("Action window started: %s", phaseName(m_state.phase).data());
    } else {
      m_actionWindowActive = false;
    }
    m_lastPhase = m_state.phase;
  }

  if (m_actionWindowActive) {
    m_actionWindowTimer = std::max(0.0f, m_actionWindowTimer - dt);

    if (m_actionWindowTimer <= 0.0f) {
      LOGI("Action window expired - auto advancing");
      nextPhase(m_state);
      m_actionWindowActive = false;
      return;
    }
  }

  if (m_actionWindowActive) {
    m_hourglassFrameTime += dt;
    const float frameRate = m_actionWindowLimit / 4.0f;
    while (m_hourglassFrameTime >= frameRate) {
      m_hourglassFrameTime -= frameRate;
      m_hourglassFrame = (m_hourglassFrame + 1) % 4;
    }
  } else {
    m_hourglassFrameTime = 0.0f;
    m_hourglassFrame = 0;
  }

  for (size_t i = 0; i < m_state.players.size(); ++i) {
    if (i >= 4)
      break;
    int current = m_state.players[i].coins;
    if (current > m_lastCoinCounts[i]) {

      float px = 0, py = 0;
      if (i == 0) {
        px = 1272 + 168;
        py = 60 + 110;
      } else if (i == 1) {
        px = 1272 + 168;
        py = 1244 + 110;
      } else if (i == 2) {
        px = 2484 + 168;
        py = 652 + 110;
      } else if (i == 3) {
        px = 60 + 168;
        py = 652 + 110;
      }

      int diff = current - m_lastCoinCounts[i];
      emitParticles(px, py, diff * 5);
    }
    m_lastCoinCounts[i] = current;
  }

  for (size_t i = 0; i < m_state.players.size(); ++i) {
    if (i >= 4)
      break;
    int currentAlive = 0;
    for (const auto &c : m_state.players[i].cards)
      if (c.alive)
        currentAlive++;

    if (currentAlive < m_lastAliveCards[i]) {

      bool severe = (m_lastPendingAction == ActionType::Assassinate ||
                     m_lastPendingAction == ActionType::Coup);

      if (severe) {

        float px = 0, py = 0;
        if (i == 0) {
          px = 1272 + 168;
          py = 60 + 110;
        } else if (i == 1) {
          px = 1272 + 168;
          py = 1244 + 110;
        } else if (i == 2) {
          px = 2484 + 168;
          py = 652 + 110;
        } else if (i == 3) {
          px = 60 + 168;
          py = 652 + 110;
        }

        emitBloodSplash(px, py, 200.0f);
        emitBloodParticles(px, py, 15);
        LOGI("Impact effect triggered for player %zu at (%.0f, %.0f)", i, px,
             py);

        triggerSwordSlash();
      }
    }
    m_lastAliveCards[i] = currentAlive;
  }
  m_lastPendingAction = m_state.pending.type;

  updateParticles(dt);
  updateBloodSplashes(dt);

  if (m_swordAnim.active) {
    m_swordAnim.timer += dt;
    if (m_swordAnim.timer >= m_swordAnim.duration) {
      m_swordAnim.active = false;
    }
  }

  if (m_state.phase == Phase::TurnStart && m_state.current != m_state.local) {

    if (m_state.current >= 0 && m_state.current < (int)m_state.players.size()) {
      botPlayTurn(m_state);

      if (m_state.phase != Phase::TurnStart)
        return;
    }
  }

  if (m_state.phase == Phase::RevealCard &&
      m_state.revealedPlayer != m_state.local &&
      m_state.revealedCardIndex < 0) {
    botHandleRevealCard(m_state);
  }

  if (m_state.phase == Phase::Resolving) {

    (void)resolveAction(m_state);
    return;
  }

  if (m_autoSkipBots) {
    fastForwardToLocal(64);
  }

  m_repeatTimerL = std::max(0.0f, m_repeatTimerL - dt);
  m_repeatTimerR = std::max(0.0f, m_repeatTimerR - dt);

  const bool q = win.keyDown(GLFW_KEY_Q);
  const bool e = win.keyDown(GLFW_KEY_E);

  if (q && m_repeatTimerL <= 0.0f) {
    m_selectedCard -= 1;
    m_repeatTimerL = m_repeatDelay;
  }
  if (e && m_repeatTimerR <= 0.0f) {
    m_selectedCard += 1;
    m_repeatTimerR = m_repeatDelay;
  }

  clampSelectedCard();

  const bool t = win.keyDown(GLFW_KEY_T);
  if (t && !m_prevT) {
    m_autoSkipBots = !m_autoSkipBots;
    LOGI("AUTO SKIP BOTS = %s", m_autoSkipBots ? "ON" : "OFF");
  }
  m_prevT = t;

  const bool f = win.keyDown(GLFW_KEY_F);
  if (f && !m_prevF) {
    fastForwardToLocal(256);
    LOGI("FAST FORWARD to local turn (current=%d local=%d)", m_state.current,
         m_state.local);
  }
  m_prevF = f;

  const bool r = win.keyDown(GLFW_KEY_R);
  if (r && !m_prevR) {
    resetGame(m_state.seed ^ 0x9E3779B9u);
  }
  m_prevR = r;

  const bool g = win.keyDown(GLFW_KEY_G);
  if (g && m_state.phase != Phase::GameOver) {

    for (int i = 0; i < (int)m_state.players.size(); ++i) {
      if (i != m_state.local) {
        m_state.players[i].alive = false;
        m_state.players[i].cards[0].alive = false;
        m_state.players[i].cards[1].alive = false;
      }
    }
    m_state.phase = Phase::GameOver;
    LOGI("DEBUG: Forced WIN (press R to reset)");
  }
  const bool h = win.keyDown(GLFW_KEY_H);
  if (h && m_state.phase != Phase::GameOver) {

    m_state.players[m_state.local].alive = false;
    m_state.players[m_state.local].cards[0].alive = false;
    m_state.players[m_state.local].cards[1].alive = false;
    m_state.phase = Phase::GameOver;
    LOGI("DEBUG: Forced LOSE (press R to reset)");
  }

  const bool esc = win.keyDown(GLFW_KEY_ESCAPE);
  if (esc) {
    m_targetMode = false;
  }

  bool myTurn =
      (m_state.phase == Phase::TurnStart && m_state.current == m_state.local);
  bool canDecide = (m_state.waitingForPlayer == m_state.local);

  if (m_state.waitingForPlayer == -1) {
    if (m_state.phase == Phase::WaitingChallenge) {
      if (m_state.pending.challengeToBlock) {

        if (m_state.local != m_state.pending.blocker)
          canDecide = true;
      } else {

        if (m_state.local != m_state.pending.actor)
          canDecide = true;
      }
    } else if (m_state.phase == Phase::WaitingBlock) {

      if (m_state.local != m_state.pending.actor)
        canDecide = true;
    }
  }

  u32 fbWU = 0, fbHU = 0;
  win.getFramebufferSize(fbWU, fbHU);
  updateUiLayout((float)fbWU, (float)fbHU);
  updatePlayerHitboxes((float)fbWU, (float)fbHU);

  float mx = 0.0f, my = 0.0f;
  win.getMousePosFb(mx, my);
  m_mouseX = mx;
  m_mouseY = my;

  m_hoverAuto = hit(m_btnAuto, mx, my);
  m_hoverIncome = hit(m_btnIncome, mx, my);
  m_hoverAid = hit(m_btnAid, mx, my);
  m_hoverCoup = hit(m_btnCoup, mx, my);
  m_hoverTax = hit(m_btnTax, mx, my);
  m_hoverAssassinate = hit(m_btnAssassinate, mx, my);
  m_hoverSteal = hit(m_btnSteal, mx, my);
  m_hoverExchange = hit(m_btnExchange, mx, my);
  m_hoverChallenge = hit(m_btnChallenge, mx, my);
  m_hoverPass = hit(m_btnPass, mx, my);

  m_hoverBlockDuke = hit(m_btnBlockDuke, mx, my);
  m_hoverBlockContessa = hit(m_btnBlockContessa, mx, my);
  m_hoverBlockCaptain = hit(m_btnBlockCaptain, mx, my);
  m_hoverBlockAmbassador = hit(m_btnBlockAmbassador, mx, my);

  m_hoverGuide = hit(m_btnGuide, mx, my);

  for (int i = 0; i < 4; ++i) {
    m_hoverPlayer[(size_t)i] = hit(m_playerBox[(size_t)i], mx, my);
  }

  if (m_showGuide && esc) {
    m_showGuide = false;
  }

  const bool clickL = win.mousePressed(GLFW_MOUSE_BUTTON_LEFT);

  if (clickL && m_hoverGuide) {
    m_showGuide = !m_showGuide;
  }

  const bool keyUp = win.keyDown(GLFW_KEY_UP);
  const bool keyDown = win.keyDown(GLFW_KEY_DOWN);
  const float lineHeight = 16.0f;

  if (keyUp) {
    m_historyScroll = std::max(0.0f, m_historyScroll - lineHeight);
  }
  if (keyDown) {
    const float maxScroll =
        std::max(0.0f, (float)m_state.history.size() * lineHeight -
                           m_historyRect.h + 20.0f);
    m_historyScroll = std::min(maxScroll, m_historyScroll + lineHeight);
  }

  int myCoins = 0;
  if (myTurn && m_state.current >= 0 &&
      m_state.current < (int)m_state.players.size()) {
    myCoins = m_state.players[(size_t)m_state.current].coins;
  }

  if (m_state.phase == Phase::RevealCard) {
    m_revealCardWaiting = true;
    if (m_state.revealedPlayer == m_state.local &&
        m_state.revealedCardIndex < 0) {

      if (clickL) {

        if (m_selectedCard >= 0 && m_selectedCard <= 1) {
          const Player &p = m_state.players[(size_t)m_state.local];
          if (p.cards[(size_t)m_selectedCard].alive) {
            m_state.revealedCardIndex = m_selectedCard;

            const Card &card = p.cards[(size_t)m_selectedCard];
            CardType requiredCard = CardType::COUNT;
            if (m_state.pending.challengeToBlock) {
              requiredCard = m_state.pending.blockingCardClaimed;
            } else {
              switch (m_state.pending.type) {
              case ActionType::Tax:
                requiredCard = CardType::Duke;
                break;
              case ActionType::Assassinate:
                requiredCard = CardType::Assassin;
                break;
              case ActionType::Steal:
                requiredCard = CardType::Captain;
                break;
              case ActionType::Exchange:
                requiredCard = CardType::Ambassador;
                break;
              default:
                break;
              }
            }
            const bool hasCard = (card.type == requiredCard);
            (void)resolveChallenge(m_state, !hasCard);
            m_revealCardWaiting = false;
          }
        }
      }
    } else if (m_state.revealedCardIndex >= 0) {

      if (clickL) {

        if (m_state.phase == Phase::Resolving) {

          m_state.revealTimer = 0.0f;
          (void)resolveAction(m_state);
          m_revealCardWaiting = false;
        }
      }
    }
    return;
  }
  m_revealCardWaiting = false;

  if (m_state.phase == Phase::ExchangeSelection) {
    if (m_state.waitingForPlayer == m_state.local) {

      static Phase lastPhase = Phase::TurnStart;
      if (lastPhase != Phase::ExchangeSelection) {
        const Player &p = m_state.players[(size_t)m_state.local];
        m_exchangeCards[0] = p.cards[0].type;
        m_exchangeCards[1] = p.cards[1].type;
        m_exchangeCards[2] = drawCard(m_state);
        m_exchangeCards[3] = drawCard(m_state);
        m_exchangeSelected = {false, false, false, false};
        m_exchangeSelectedCount = 0;
        LOGI("Exchange: Drew 2 cards, player has 4 total");
      }
      lastPhase = m_state.phase;

      if (clickL) {
        float mx = 0.0f, my = 0.0f;
        win.getMousePosFb(mx, my);
        u32 fbW = 0, fbH = 0;
        win.getFramebufferSize(fbW, fbH);
        const float W = (float)fbW;
        const float H = (float)fbH;

        const float exchangeCardW = 140.0f;
        const float exchangeCardH = 200.0f;
        const float exchangeGap = 20.0f;
        const float startX =
            W * 0.5f - (exchangeCardW * 4.0f + exchangeGap * 3.0f) * 0.5f;
        const float startY = H * 0.5f - exchangeCardH * 0.5f;

        for (int i = 0; i < 4; ++i) {
          const bool selected = m_exchangeSelected[i];
          Rect r{};
          r.x = startX + i * (exchangeCardW + exchangeGap);
          r.y = selected ? startY - 20.0f : startY;
          r.w = exchangeCardW;
          r.h = exchangeCardH;

          if (hit(r, mx, my)) {
            m_exchangeSelected[i] = !m_exchangeSelected[i];
          }
        }
      }

      const bool k1 = win.keyDown(GLFW_KEY_1);
      const bool k2 = win.keyDown(GLFW_KEY_2);
      const bool k3 = win.keyDown(GLFW_KEY_3);
      const bool k4 = win.keyDown(GLFW_KEY_4);

      static bool prevK1 = false, prevK2 = false, prevK3 = false,
                  prevK4 = false;

      if (k1 && !prevK1)
        m_exchangeSelected[0] = !m_exchangeSelected[0];
      if (k2 && !prevK2)
        m_exchangeSelected[1] = !m_exchangeSelected[1];
      if (k3 && !prevK3)
        m_exchangeSelected[2] = !m_exchangeSelected[2];
      if (k4 && !prevK4)
        m_exchangeSelected[3] = !m_exchangeSelected[3];

      prevK1 = k1;
      prevK2 = k2;
      prevK3 = k3;
      prevK4 = k4;

      m_exchangeSelectedCount = 0;
      for (int i = 0; i < 4; ++i)
        if (m_exchangeSelected[i])
          m_exchangeSelectedCount++;

      const bool enter = win.keyDown(GLFW_KEY_ENTER);
      static bool prevEnter = false;
      if (enter && !prevEnter && m_exchangeSelectedCount == 2) {

        Player &p = m_state.players[(size_t)m_state.local];
        int selectedIdx = 0;
        for (int i = 0; i < 4 && selectedIdx < 2; ++i) {
          if (m_exchangeSelected[i]) {
            p.cards[selectedIdx].type = m_exchangeCards[i];
            selectedIdx++;
          }
        }

        for (int i = 0; i < 4; ++i) {
          if (!m_exchangeSelected[i]) {
            returnCard(m_state, m_exchangeCards[i]);
          }
        }

        shuffleDeck(m_state);

        m_state.pending = PendingAction{};
        m_state.phase = Phase::TurnStart;
        advanceTurn(m_state);

        LOGI("Exchange completed");
      }
      prevEnter = enter;
    }
    return;
  }

  if (m_targetMode) {
    if (clickL) {
      int picked = -1;
      for (int p = 1; p <= 3; ++p) {
        if (m_hoverPlayer[(size_t)p] && isPlayerAlive(m_state, p)) {
          picked = p;
          break;
        }
      }

      if (picked >= 1 && picked <= 3) {
        if (myTurn && m_state.phase == Phase::TurnStart) {
          bool ok = false;
          if (m_pendingTargetAction == ActionType::Coup && myCoins >= 7) {
            ok =
                startAction(m_state, ActionType::Coup, m_state.current, picked);
          } else if (m_pendingTargetAction == ActionType::Assassinate &&
                     myCoins >= 3) {
            ok = startAction(m_state, ActionType::Assassinate, m_state.current,
                             picked);
          } else if (m_pendingTargetAction == ActionType::Steal) {
            ok = startAction(m_state, ActionType::Steal, m_state.current,
                             picked);
          }

          if (ok && m_autoSkipBots)
            fastForwardToLocal(256);
        }
        m_targetMode = false;
      } else {

        m_targetMode = false;
      }
    }
    return;
  }

  if (clickL) {
    if (m_hoverAuto) {
      m_autoSkipBots = !m_autoSkipBots;
      LOGI("AUTO SKIP BOTS = %s", m_autoSkipBots ? "ON" : "OFF");
    }

    if (myTurn && m_state.phase == Phase::TurnStart) {
      if (m_hoverIncome) {
        (void)startAction(m_state, ActionType::Income, m_state.current);
        if (m_autoSkipBots)
          fastForwardToLocal(256);
      } else if (m_hoverAid) {
        (void)startAction(m_state, ActionType::ForeignAid, m_state.current);
        if (m_autoSkipBots)
          fastForwardToLocal(256);
      } else if (m_hoverCoup && myCoins >= 7) {
        m_targetMode = true;
        m_pendingTargetAction = ActionType::Coup;
      } else if (m_hoverTax) {
        (void)startAction(m_state, ActionType::Tax, m_state.current);
        if (m_autoSkipBots)
          fastForwardToLocal(256);
      } else if (m_hoverAssassinate && myCoins >= 3) {
        m_targetMode = true;
        m_pendingTargetAction = ActionType::Assassinate;
      } else if (m_hoverSteal) {
        m_targetMode = true;
        m_pendingTargetAction = ActionType::Steal;
      } else if (m_hoverExchange) {
        (void)startAction(m_state, ActionType::Exchange, m_state.current);
        if (m_autoSkipBots)
          fastForwardToLocal(256);
      }
    }

    if (canDecide) {
      if (m_hoverChallenge) {
        if (m_state.phase == Phase::WaitingChallenge) {
          if (m_state.pending.challengeToBlock)
            (void)challengeBlock(m_state, m_state.local);
          else
            (void)challengeAction(m_state, m_state.local);
        }
      } else if (m_hoverPass && m_actionWindowActive) {

        nextPhase(m_state);
      }

      else if (m_hoverBlockDuke && m_state.phase == Phase::WaitingBlock) {
        if (m_state.pending.type == ActionType::ForeignAid)
          (void)blockAction(m_state, m_state.local, CardType::Duke);
      } else if (m_hoverBlockContessa && m_state.phase == Phase::WaitingBlock) {
        if (m_state.pending.type == ActionType::Assassinate)
          (void)blockAction(m_state, m_state.local, CardType::Contessa);
      } else if (m_hoverBlockCaptain && m_state.phase == Phase::WaitingBlock) {
        if (m_state.pending.type == ActionType::Steal)
          (void)blockAction(m_state, m_state.local, CardType::Captain);
      } else if (m_hoverBlockAmbassador &&
                 m_state.phase == Phase::WaitingBlock) {
        if (m_state.pending.type == ActionType::Steal)
          (void)blockAction(m_state, m_state.local, CardType::Ambassador);
      }
    }
  }

  const bool k1 = win.keyDown(GLFW_KEY_1);
  const bool k2 = win.keyDown(GLFW_KEY_2);
  const bool k3 = win.keyDown(GLFW_KEY_3);
  const bool k4 = win.keyDown(GLFW_KEY_4);
  const bool k5 = win.keyDown(GLFW_KEY_5);
  const bool k6 = win.keyDown(GLFW_KEY_6);
  const bool k7 = win.keyDown(GLFW_KEY_7);

  if (myTurn && m_state.phase == Phase::TurnStart) {
    if (k1 && !m_prev1) {
      (void)startAction(m_state, ActionType::Income, m_state.current);
      if (m_autoSkipBots)
        fastForwardToLocal(256);
    }

    if (k2 && !m_prev2) {
      (void)startAction(m_state, ActionType::ForeignAid, m_state.current);
      if (m_autoSkipBots)
        fastForwardToLocal(256);
    }

    if (k3 && !m_prev3) {
      if (myCoins >= 7) {
        m_targetMode = true;
        m_pendingTargetAction = ActionType::Coup;
      } else {
        LOGI("Coup precisa de 7 coins (atual=%d)", myCoins);
      }
    }

    if (k4 && !m_prev4) {
      (void)startAction(m_state, ActionType::Tax, m_state.current);
      if (m_autoSkipBots)
        fastForwardToLocal(256);
    }

    if (k5 && !m_prev5) {
      if (myCoins >= 3) {
        m_targetMode = true;
        m_pendingTargetAction = ActionType::Assassinate;
      } else {
        LOGI("Assassinate precisa de 3 coins (atual=%d)", myCoins);
      }
    }

    if (k6 && !m_prev6) {
      m_targetMode = true;
      m_pendingTargetAction = ActionType::Steal;
    }

    if (k7 && !m_prev7) {
      (void)startAction(m_state, ActionType::Exchange, m_state.current);
      if (m_autoSkipBots)
        fastForwardToLocal(256);
    }
  }

  if (canDecide) {
    const bool kC = win.keyDown(GLFW_KEY_C);
    const bool kP = win.keyDown(GLFW_KEY_P);

    if (kC && !m_prevC && m_state.phase == Phase::WaitingChallenge) {
      if (m_state.pending.challengeToBlock)
        (void)challengeBlock(m_state, m_state.local);
      else
        (void)challengeAction(m_state, m_state.local);
    }

    if (kP && !m_prevP && m_actionWindowActive) {
      nextPhase(m_state);
    }

    m_prevC = kC;
    m_prevP = kP;
  }

  m_prev1 = k1;
  m_prev2 = k2;
  m_prev3 = k3;
  m_prev4 = k4;
  m_prev5 = k5;
  m_prev6 = k6;
  m_prev7 = k7;

  const bool space = win.keyDown(GLFW_KEY_SPACE);
  if (space && !m_prevSpace) {
    const int p = m_state.local;
    if (loseInfluence(m_state, p, m_selectedCard)) {
      LOGI("P%d lost card: %d", p, m_selectedCard);
    }
  }
  m_prevSpace = space;

  (void)dt;
}

void SceneCoup::render(Renderer2D &r2d, VulkanContext &vk, uint32_t fbW,
                       uint32_t fbH) {
  if (!r2d.beginFrame(vk, fbW, fbH))
    return;

  if (!texReady(m_table) || !texReady(m_cardBack) || !texReady(m_placeholder)) {
    (void)r2d.endFrame(vk, fbW, fbH);
    return;
  }

  const float W = (float)fbW;
  const float H = (float)fbH;
  const float time = (float)glfwGetTime();

  {
    SpriteDraw d{};
    d.x = 0.0f;
    d.y = 0.0f;
    d.w = W;
    d.h = H;
    d.rotRad = 0.0f;
    d.r = 1.0f;
    d.g = 1.0f;
    d.b = 1.0f;
    d.a = 1.0f;
    r2d.submit(m_table, d);
  }

  const float cardW = 160.0f;
  const float cardH = 220.0f;
  const float cardGap = 16.0f;
  const float coin = 46.0f;
  const float coinGap = 7.0f;

  for (int p = 0; p < 4; ++p) {
    const auto &pl = m_state.players[(size_t)p];
    const Rect &box = m_playerBox[(size_t)p];
    const bool isLocal = (p == m_state.local);

    for (int i = 0; i < 2; ++i) {
      const bool alive = pl.cards[(size_t)i].alive;
      const bool revealFace = (isLocal && alive);

      if (!alive || revealFace)
        continue;

      SpriteDraw d{};
      d.x = box.x + (i == 0 ? 0.0f : (cardW + cardGap));
      d.y = box.y;
      d.w = cardW;
      d.h = cardH;
      d.rotRad = 0.0f;
      d.r = 1.0f;
      d.g = 1.0f;
      d.b = 1.0f;
      d.a = 1.0f;

      r2d.submit(m_cardBack, d);
    }
  }

  for (int cardType = 0; cardType < 5; ++cardType) {
    for (int p = 0; p < 4; ++p) {
      const auto &pl = m_state.players[(size_t)p];
      const Rect &box = m_playerBox[(size_t)p];
      const bool isLocal = (p == m_state.local);

      for (int i = 0; i < 2; ++i) {
        const bool alive = pl.cards[(size_t)i].alive;
        const bool revealFace = (isLocal && alive);

        if (!revealFace || (int)pl.cards[(size_t)i].type != cardType)
          continue;

        const bool sel = (isLocal && i == m_selectedCard &&
                          m_state.current == m_state.local &&
                          m_state.phase != Phase::GameOver);

        float baseX = box.x + (i == 0 ? 0.0f : (cardW + cardGap));
        float baseY = box.y;
        float centerX = baseX + cardW * 0.5f;
        float centerY = baseY + cardH * 0.5f;

        float dx = m_mouseX - centerX;
        float dy = m_mouseY - centerY;

        bool hover = (isLocal && m_hoverPlayer[(size_t)p]);
        float liftFactor = (sel ? 2.5f : (hover ? 1.5f : 1.0f));

        float offX = dx * -0.04f * liftFactor;
        float offY = dy * -0.04f * liftFactor;

        offX = std::clamp(offX, -15.0f, 15.0f);
        offY = std::clamp(offY, -15.0f, 15.0f);

        float tiltRot = dx * 0.0005f * liftFactor;

        tiltRot = std::clamp(tiltRot, -0.1f, 0.1f);

        SpriteDraw shadow{};

        float sOffX = std::clamp(dx * 0.01f, -10.0f, 10.0f);
        float sOffY = std::clamp(dy * 0.01f, -10.0f, 10.0f);

        shadow.x = baseX + 20.0f + sOffX;
        shadow.y = baseY + 20.0f + sOffY;
        shadow.w = cardW;
        shadow.h = cardH;
        shadow.rotRad = tiltRot;
        shadow.r = 0.0f;
        shadow.g = 0.0f;
        shadow.b = 0.0f;
        shadow.a = 0.4f - (liftFactor * 0.05f);

        r2d.submit(m_whiteTex, shadow);

        SpriteDraw d{};
        d.x = baseX + offX;
        d.y = baseY + offY;
        d.w = cardW;
        d.h = cardH;
        d.rotRad = tiltRot;

        if (sel) {
          d.y -= 20.0f;
        } else if (hover) {
          d.y -= 8.0f;
        }

        if (sel) {
          d.r = 1.2f;
          d.g = 1.2f;
          d.b = 1.0f;
          d.a = 1.0f;
        } else {
          d.r = 1.0f;
          d.g = 1.0f;
          d.b = 1.0f;
          d.a = 1.0f;
        }

        r2d.submit(texForCard(pl.cards[(size_t)i].type), d);
      }
    }
  }

  for (int p = 0; p < 4; ++p) {
    const auto &pl = m_state.players[(size_t)p];
    const Rect &box = m_playerBox[(size_t)p];

    for (int i = 0; i < 2; ++i) {
      const bool alive = pl.cards[(size_t)i].alive;
      if (alive)
        continue;

      SpriteDraw d{};
      d.x = box.x + (i == 0 ? 0.0f : (cardW + cardGap));
      d.y = box.y;
      d.w = cardW;
      d.h = cardH;
      d.rotRad = 0.0f;

      d.r = 0.35f;
      d.g = 0.35f;
      d.b = 0.35f;
      d.a = 0.9f;

      r2d.submit(texForCard(pl.cards[(size_t)i].type), d);
    }
  }

  for (int p = 0; p < 4; ++p) {
    const auto &pl = m_state.players[(size_t)p];
    const Rect &box = m_playerBox[(size_t)p];

    for (int c = 0; c < pl.coins; ++c) {
      SpriteDraw d{};

      float coinX = box.x + (float)c * (coin + coinGap);
      float coinY = 0.0f;

      if (p == 0)

      {
        coinY = box.y - coin - 10.0f;
      } else if (p == 1)

      {
        coinY = box.y + cardH + 10.0f;
      } else if (p == 2)

      {
        coinX = box.x - (float)(c + 1) * (coin + coinGap);
        coinY = box.y + cardH * 0.5f - coin * 0.5f;
      } else

      {
        coinX = box.x + box.w + (float)c * (coin + coinGap) + 10.0f;
        coinY = box.y + cardH * 0.5f - coin * 0.5f;
      }

      d.x = coinX;
      d.y = coinY;
      d.w = coin;
      d.h = coin;
      d.rotRad = 0.0f;

      d.r = 1.0f;
      d.g = 1.0f;
      d.b = 1.0f;
      d.a = 1.0f;

      const Texture2D &coinTexture =
          texReady(m_coinTex) ? m_coinTex : m_placeholder;

      if (!texReady(m_coinTex)) {
        d.r = 1.0f;
        d.g = 0.92f;
        d.b = 0.20f;
      }
      r2d.submit(coinTexture, d);
    }
  }

  {
    const bool myTurn =
        (m_state.phase != Phase::GameOver && m_state.current == m_state.local);

    SpriteDraw d{};
    d.x = 18.0f;
    d.y = H - 18.0f - 32.0f;

    float scale = 1.0f;
    if (myTurn) {
      scale = 1.0f + 0.1f * sin(time * 5.0f);
    }
    float baseSize = 32.0f;
    d.w = baseSize * scale;
    d.h = baseSize * scale;

    d.x -= (d.w - baseSize) * 0.5f;
    d.y -= (d.h - baseSize) * 0.5f;

    d.rotRad = 0.0f;

    if (m_state.phase == Phase::GameOver) {
      d.r = 0.25f;
      d.g = 0.25f;
      d.b = 0.25f;
      d.a = 0.85f;
    } else if (myTurn) {
      d.r = 0.20f;
      d.g = 0.85f;
      d.b = 0.25f;
      d.a = 0.90f;
    } else {
      d.r = 0.85f;
      d.g = 0.25f;
      d.b = 0.25f;
      d.a = 0.90f;
    }

    r2d.submit(m_cardBack, d);
  }

  if (m_targetMode) {

    SpriteDraw banner{};
    banner.x = W * 0.5f - 180.0f;
    banner.y = H * 0.5f + 120.0f;
    banner.w = 360.0f;
    banner.h = 50.0f;
    banner.rotRad = 0.0f;
    banner.r = 0.15f;
    banner.g = 0.15f;
    banner.b = 0.2f;
    banner.a = 0.95f;
    r2d.submit(m_whiteTex, banner);

    updatePlayerHitboxes(W, H);
    for (int p = 1; p <= 3; ++p) {
      if (!isPlayerAlive(m_state, p))
        continue;

      const Rect &r = m_playerBox[(size_t)p];

      const float borderW = 4.0f;

      SpriteDraw top{};
      top.x = r.x - borderW;
      top.y = r.y + r.h;
      top.w = r.w + borderW * 2.0f;
      top.h = borderW;
      top.rotRad = 0.0f;
      top.r = 1.0f;
      top.g = 0.2f;
      top.b = 0.2f;
      top.a = 0.9f;
      r2d.submit(m_whiteTex, top);

      SpriteDraw bottom{};
      bottom.x = r.x - borderW;
      bottom.y = r.y - borderW;
      bottom.w = r.w + borderW * 2.0f;
      bottom.h = borderW;
      bottom.rotRad = 0.0f;
      bottom.r = 1.0f;
      bottom.g = 0.2f;
      bottom.b = 0.2f;
      bottom.a = 0.9f;
      r2d.submit(m_whiteTex, bottom);

      SpriteDraw left{};
      left.x = r.x - borderW;
      left.y = r.y;
      left.w = borderW;
      left.h = r.h;
      left.rotRad = 0.0f;
      left.r = 1.0f;
      left.g = 0.2f;
      left.b = 0.2f;
      left.a = 0.9f;
      r2d.submit(m_whiteTex, left);

      SpriteDraw right{};
      right.x = r.x + r.w;
      right.y = r.y;
      right.w = borderW;
      right.h = r.h;
      right.rotRad = 0.0f;
      right.r = 1.0f;
      right.g = 0.2f;
      right.b = 0.2f;
      right.a = 0.9f;
      r2d.submit(m_whiteTex, right);
    }
  }

  if (m_actionWindowActive && m_actionWindowTimer > 0.0f) {
    const float btnSize = 90.0f;
    const float hourglassSize = 256.0f;
    const float hourglassX = W * 0.5f - hourglassSize * 0.5f;

    const float hourglassY = H * 0.5f + btnSize * 0.5f + 27.0f;

    SpriteDraw hourglass{};
    hourglass.x = hourglassX;
    hourglass.y = hourglassY;
    hourglass.w = hourglassSize;
    hourglass.h = hourglassSize;
    hourglass.rotRad = 0.0f;
    hourglass.r = 1.0f;
    hourglass.g = 1.0f;
    hourglass.b = 1.0f;
    hourglass.a = 1.0f;
    r2d.submit(m_hourglassTex[m_hourglassFrame], hourglass);

    const float timeRatio = m_actionWindowTimer / m_actionWindowLimit;
    float barR, barG, barB;
    if (timeRatio > 0.6f) {
      barR = 0.2f;
      barG = 0.9f;
      barB = 0.2f;
    } else if (timeRatio > 0.3f) {
      barR = 0.9f;
      barG = 0.9f;
      barB = 0.2f;
    } else {
      barR = 0.9f;
      barG = 0.2f;
      barB = 0.2f;
    }

    const float barW = 200.0f;
    const float barH = 8.0f;
    const float barX = W * 0.5f - barW * 0.5f;
    const float barY = hourglassY + hourglassSize + 10.0f;

    SpriteDraw barBg{};
    barBg.x = barX;
    barBg.y = barY;
    barBg.w = barW;
    barBg.h = barH;
    barBg.rotRad = 0.0f;
    barBg.r = 0.15f;
    barBg.g = 0.15f;
    barBg.b = 0.15f;
    barBg.a = 1.0f;
    r2d.submit(m_whiteTex, barBg);

    const float fillW = barW * timeRatio;
    if (fillW > 0.0f) {
      SpriteDraw barFill{};
      barFill.x = barX;
      barFill.y = barY;
      barFill.w = fillW;
      barFill.h = barH;
      barFill.rotRad = 0.0f;
      barFill.r = barR;
      barFill.g = barG;
      barFill.b = barB;
      barFill.a = 1.0f;
      r2d.submit(m_whiteTex, barFill);
    }
  }

  updateUiLayout(W, H);

  const bool myTurn =
      (m_state.phase == Phase::TurnStart && m_state.current == m_state.local);
  const bool canDecide = (m_state.waitingForPlayer == m_state.local);
  int myCoins = 0;
  if (myTurn && m_state.current >= 0 &&
      m_state.current < (int)m_state.players.size()) {
    myCoins = m_state.players[(size_t)m_state.current].coins;
  }

  if (m_state.phase == Phase::RevealCard) {

    SpriteDraw overlay{};
    overlay.x = 0.0f;
    overlay.y = 0.0f;
    overlay.w = W;
    overlay.h = H;
    overlay.rotRad = 0.0f;
    overlay.r = 0.0f;
    overlay.g = 0.0f;
    overlay.b = 0.0f;
    overlay.a = 0.7f;
    overlay.a = 0.7f;
    r2d.submit(m_whiteTex, overlay);
  }

  renderBloodSplashes(r2d);

  renderParticles(r2d);

  renderSword(r2d);

  if (m_state.phase == Phase::GameOver) {

    SpriteDraw overlay{};
    overlay.x = 0.0f;
    overlay.y = 0.0f;
    overlay.w = W;
    overlay.h = H;
    overlay.rotRad = 0.0f;
    overlay.r = 0.0f;
    overlay.g = 0.0f;
    overlay.b = 0.0f;
    overlay.a = 0.85f;
    r2d.submit(m_whiteTex, overlay);

    bool won = false;
    if (m_state.local >= 0 && m_state.local < (int)m_state.players.size()) {
      if (isPlayerAlive(m_state, m_state.local))
        won = true;
    }

    const Texture2D &endTex = won ? m_winTex : m_loseTex;
    if (texReady(endTex)) {
      float imgW = 1200.0f;
      float imgH = 800.0f;
      float imgX = (W - imgW) * 0.5f;
      float imgY = (H - imgH) * 0.5f;

      SpriteDraw img{};
      img.x = imgX;
      img.y = imgY;
      img.w = imgW;
      img.h = imgH;
      img.rotRad = 0.0f;
      img.r = 1.0f;
      img.g = 1.0f;
      img.b = 1.0f;
      img.a = 1.0f;
      r2d.submit(endTex, img);
    }
  }

  if (m_state.phase == Phase::RevealCard) {

    if (m_state.revealedPlayer >= 0 &&
        m_state.revealedPlayer < (int)m_state.players.size() &&
        m_state.revealedCardIndex >= 0 && m_state.revealedCardIndex <= 1) {
      const Player &p = m_state.players[(size_t)m_state.revealedPlayer];
      const Card &card = p.cards[(size_t)m_state.revealedCardIndex];

      CardType requiredCard = CardType::COUNT;
      if (m_state.pending.challengeToBlock) {
        requiredCard = m_state.pending.blockingCardClaimed;
      } else {
        switch (m_state.pending.type) {
        case ActionType::Tax:
          requiredCard = CardType::Duke;
          break;
        case ActionType::Assassinate:
          requiredCard = CardType::Assassin;
          break;
        case ActionType::Steal:
          requiredCard = CardType::Captain;
          break;
        case ActionType::Exchange:
          requiredCard = CardType::Ambassador;
          break;
        default:
          break;
        }
      }

      const bool hasCard =
          (requiredCard != CardType::COUNT && card.type == requiredCard);

      if (requiredCard != CardType::COUNT) {
        const Texture2D &reqTex = texForCard(requiredCard);
        SpriteDraw reqDraw{};
        reqDraw.x = W * 0.5f - cardW * 2.5f - 40.0f;
        reqDraw.y = H * 0.5f - cardH * 1.5f;
        reqDraw.w = cardW * 2.0f;
        reqDraw.h = cardH * 2.0f;
        reqDraw.rotRad = 0.0f;
        reqDraw.r = 0.7f;
        reqDraw.g = 0.7f;
        reqDraw.b = 0.7f;
        reqDraw.a = 0.6f;
        r2d.submit(reqTex, reqDraw);
      }

      const Texture2D &tex = texForCard(card.type);
      SpriteDraw cardDraw{};
      cardDraw.x = W * 0.5f - cardW * 1.0f + 40.0f;
      cardDraw.y = H * 0.5f - cardH * 1.5f;
      cardDraw.w = cardW * 2.0f;
      cardDraw.h = cardH * 2.0f;
      cardDraw.rotRad = 0.0f;

      if (hasCard) {
        cardDraw.r = 0.3f;
        cardDraw.g = 1.0f;
        cardDraw.b = 0.3f;
      } else {
        cardDraw.r = 1.0f;
        cardDraw.g = 0.3f;
        cardDraw.b = 0.3f;
      }
      cardDraw.a = 1.0f;
      r2d.submit(tex, cardDraw);

      SpriteDraw result{};
      result.x = W * 0.5f - 50.0f;
      result.y = H * 0.5f - 50.0f;
      result.w = 100.0f;
      result.h = 100.0f;
      result.rotRad = 0.0f;
      if (hasCard) {
        result.r = 0.2f;
        result.g = 0.9f;
        result.b = 0.2f;
      } else {
        result.r = 0.9f;
        result.g = 0.2f;
        result.b = 0.2f;
      }
      result.a = 0.8f;
      r2d.submit(m_whiteTex, result);
    }
  }

  if (m_state.phase == Phase::ExchangeSelection &&
      m_state.waitingForPlayer == m_state.local) {

    SpriteDraw overlay{};
    overlay.x = 0.0f;
    overlay.y = 0.0f;
    overlay.w = W;
    overlay.h = H;
    overlay.rotRad = 0.0f;
    overlay.r = 0.0f;
    overlay.g = 0.0f;
    overlay.b = 0.0f;
    overlay.a = 0.7f;
    r2d.submit(m_whiteTex, overlay);

    SpriteDraw titleBg{};
    titleBg.x = W * 0.5f - 200.0f;
    titleBg.y = H - 150.0f;
    titleBg.w = 400.0f;
    titleBg.h = 50.0f;
    titleBg.rotRad = 0.0f;
    titleBg.r = 0.2f;
    titleBg.g = 0.6f;
    titleBg.b = 0.3f;
    titleBg.a = 0.9f;
    r2d.submit(m_whiteTex, titleBg);

    const float exchangeCardW = 140.0f;
    const float exchangeCardH = 200.0f;
    const float exchangeGap = 20.0f;
    const float startX =
        W * 0.5f - (exchangeCardW * 4.0f + exchangeGap * 3.0f) * 0.5f;
    const float startY = H * 0.5f - exchangeCardH * 0.5f;

    for (int i = 0; i < 4; ++i) {
      const Texture2D &tex = texForCard(m_exchangeCards[i]);
      const bool selected = m_exchangeSelected[i];

      SpriteDraw cardDraw{};
      cardDraw.x = startX + i * (exchangeCardW + exchangeGap);
      cardDraw.y = selected ? startY - 20.0f : startY;
      cardDraw.w = exchangeCardW;
      cardDraw.h = exchangeCardH;
      cardDraw.rotRad = 0.0f;

      if (selected) {
        cardDraw.r = 0.3f;
        cardDraw.g = 1.0f;
        cardDraw.b = 0.3f;
      } else {
        cardDraw.r = 1.0f;
        cardDraw.g = 1.0f;
        cardDraw.b = 1.0f;
      }
      cardDraw.a = 1.0f;
      r2d.submit(tex, cardDraw);

      if (selected) {
        SpriteDraw selIndicator{};
        selIndicator.x = cardDraw.x + exchangeCardW * 0.5f - 20.0f;
        selIndicator.y = cardDraw.y - 40.0f;
        selIndicator.w = 40.0f;
        selIndicator.h = 40.0f;
        selIndicator.rotRad = 0.0f;
        selIndicator.r = 0.2f;
        selIndicator.g = 0.9f;
        selIndicator.b = 0.2f;
        selIndicator.a = 0.9f;
        r2d.submit(m_whiteTex, selIndicator);
      }
    }

    SpriteDraw instrBg{};
    instrBg.x = W * 0.5f - 250.0f;
    instrBg.y = startY + exchangeCardH + 30.0f;
    instrBg.w = 500.0f;
    instrBg.h = 60.0f;
    instrBg.rotRad = 0.0f;
    instrBg.r = 0.15f;
    instrBg.g = 0.15f;
    instrBg.b = 0.15f;
    instrBg.a = 0.9f;
    r2d.submit(m_whiteTex, instrBg);

    SpriteDraw countBg{};
    countBg.x = W * 0.5f - 100.0f;
    countBg.y = startY + exchangeCardH + 100.0f;
    countBg.w = 200.0f;
    countBg.h = 40.0f;
    countBg.rotRad = 0.0f;
    if (m_exchangeSelectedCount == 2) {
      countBg.r = 0.2f;
      countBg.g = 0.9f;
      countBg.b = 0.2f;
    } else {
      countBg.r = 0.9f;
      countBg.g = 0.6f;
      countBg.b = 0.2f;
    }
    countBg.a = 0.9f;
    r2d.submit(m_whiteTex, countBg);
  }

  auto drawBtn = [&](const Rect &r, bool hover, bool enabled, float rr,
                     float gg, float bb) {
    SpriteDraw d{};
    d.x = r.x;
    d.y = r.y;
    d.w = r.w;
    d.h = r.h;
    d.rotRad = 0.0f;

    if (hover && enabled) {
      float scale = 1.1f;
      float dw = d.w * (scale - 1.0f);
      float dh = d.h * (scale - 1.0f);
      d.x -= dw * 0.5f;
      d.y -= dh * 0.5f;
      d.w *= scale;
      d.h *= scale;
    }

    if (!enabled) {
      d.r = rr * 0.35f;
      d.g = gg * 0.35f;
      d.b = bb * 0.35f;
      d.a = 0.55f;
    } else if (hover) {
      d.r = rr * 1.10f;
      d.g = gg * 1.10f;
      d.b = bb * 1.10f;
      d.a = 0.95f;
    } else {
      d.r = rr;
      d.g = gg;
      d.b = bb;
      d.a = 0.85f;
    }

    const Texture2D &btnTex = texReady(m_button) ? m_button : m_placeholder;
    r2d.submit(btnTex, d);
  };

  auto drawBtnTex = [&](const Rect &r, const Texture2D &tex, bool hover,
                        bool enabled) {
    SpriteDraw d{};
    d.x = r.x;
    d.y = r.y;
    d.w = r.w;
    d.h = r.h;
    d.rotRad = 0.0f;

    if (hover && enabled) {
      float scale = 1.1f;
      float dw = d.w * (scale - 1.0f);
      float dh = d.h * (scale - 1.0f);
      d.x -= dw * 0.5f;
      d.y -= dh * 0.5f;
      d.w *= scale;
      d.h *= scale;
    }

    if (!enabled) {
      d.r = 0.4f;
      d.g = 0.4f;
      d.b = 0.4f;
      d.a = 0.4f;
    } else if (hover) {
      d.r = 1.2f;
      d.g = 1.2f;
      d.b = 1.2f;
      d.a = 1.0f;
    } else {
      d.r = 1.0f;
      d.g = 1.0f;
      d.b = 1.0f;
      d.a = 0.9f;
    }

    r2d.submit(tex, d);
  };

  drawBtn(m_btnAuto, m_hoverAuto, true, m_autoSkipBots ? 0.20f : 0.25f,
          m_autoSkipBots ? 0.85f : 0.25f, m_autoSkipBots ? 0.25f : 0.25f);

  if (myTurn) {
    drawBtnTex(m_btnIncome, m_btnIncomeTex, m_hoverIncome, true);
    drawBtnTex(m_btnAid, m_btnForeignAidTex, m_hoverAid, true);
    drawBtnTex(m_btnCoup, m_btnCoupTex, m_hoverCoup, myCoins >= 7);
  }

  if (myTurn) {
    drawBtnTex(m_btnTax, m_btnTaxTex, m_hoverTax, true);
    drawBtnTex(m_btnAssassinate, m_btnAssassinateTex, m_hoverAssassinate,
               myCoins >= 3);
    drawBtnTex(m_btnSteal, m_btnStealTex, m_hoverSteal, true);
    drawBtnTex(m_btnExchange, m_btnExchangeTex, m_hoverExchange, true);
  }

  if (m_actionWindowActive) {

    const bool showChallenge =
        canDecide && m_state.phase == Phase::WaitingChallenge;
    drawBtnTex(m_btnChallenge, m_btnChallengeTex, m_hoverChallenge,
               showChallenge);
    drawBtnTex(m_btnPass, m_btnPassTex, m_hoverPass, true);
  }

  if (canDecide && m_state.phase == Phase::WaitingBlock &&
      m_actionWindowActive) {
    const ActionType pendingAction = m_state.pending.type;

    if (pendingAction == ActionType::ForeignAid) {
      drawBtnTex(m_btnBlockDuke, m_btnBlockDukeTex, m_hoverBlockDuke, true);
    } else if (pendingAction == ActionType::Assassinate) {
      drawBtnTex(m_btnBlockContessa, m_btnBlockContessaTex,
                 m_hoverBlockContessa, true);
    } else if (pendingAction == ActionType::Steal) {
      drawBtnTex(m_btnBlockCaptain, m_btnBlockCaptainTex, m_hoverBlockCaptain,
                 true);
      drawBtnTex(m_btnBlockAmbassador, m_btnBlockAmbassadorTex,
                 m_hoverBlockAmbassador, true);
    }
  }

  if (texReady(m_btnGuideTex)) {
    SpriteDraw d{};
    d.x = m_btnGuide.x;
    d.y = m_btnGuide.y;
    d.w = m_btnGuide.w;
    d.h = m_btnGuide.h;
    d.rotRad = 0.0f;
    d.r = m_hoverGuide ? 1.2f : 1.0f;
    d.g = m_hoverGuide ? 1.2f : 1.0f;
    d.b = m_hoverGuide ? 1.2f : 1.0f;
    d.a = 1.0f;
    r2d.submit(m_btnGuideTex, d);
  }

  if (m_showGuide && texReady(m_guideTex)) {

    SpriteDraw overlay{};
    overlay.x = 0.0f;
    overlay.y = 0.0f;
    overlay.w = W;
    overlay.h = H;
    overlay.rotRad = 0.0f;
    overlay.r = 0.0f;
    overlay.g = 0.0f;
    overlay.b = 0.0f;
    overlay.a = 0.85f;
    r2d.submit(m_whiteTex, overlay);

    float guideW = 1200.0f;
    float guideH = 1600.0f;
    float guideX = (W - guideW) * 0.5f;
    float guideY = (H - guideH) * 0.5f;

    SpriteDraw guide{};
    guide.x = guideX;
    guide.y = guideY;
    guide.w = guideW;
    guide.h = guideH;
    guide.rotRad = 0.0f;
    guide.r = 1.0f;
    guide.g = 1.0f;
    guide.b = 1.0f;
    guide.a = 1.0f;
    r2d.submit(m_guideTex, guide);
  }

  (void)r2d.endFrame(vk, fbW, fbH);
}

void SceneCoup::emitParticles(float x, float y, int count) {
  for (int i = 0; i < count; ++i) {
    Particle p;
    p.x = x;
    p.y = y;

    float ang = (float)(rand() % 360) * 3.14159f / 180.0f;
    float speed = (float)(rand() % 300 + 100);

    p.vx = cos(ang) * speed;
    p.vy = sin(ang) * speed;

    p.life = 1.5f + (float)(rand() % 100) / 100.0f;
    p.scale = (float)(rand() % 20 + 20);

    p.r = 1.0f;
    p.g = 0.84f;
    p.b = 0.0f;

    m_particles.push_back(p);
  }
}

void SceneCoup::updateParticles(float dt) {
  for (auto &p : m_particles) {
    p.x += p.vx * dt;
    p.y += p.vy * dt;
    p.life -= dt;

    p.vx *= 0.95f;
    p.vy *= 0.95f;
  }

  std::erase_if(m_particles, [](const Particle &p) { return p.life <= 0.0f; });
}

void SceneCoup::renderParticles(Renderer2D &r2d) {
  for (const auto &p : m_particles) {
    SpriteDraw s{};
    s.x = p.x - p.scale * 0.5f;
    s.y = p.y - p.scale * 0.5f;
    s.w = p.scale;
    s.h = p.scale;
    s.a = (p.life < 0.5f) ? (p.life / 0.5f) : 1.0f;

    bool isBlood = (p.r > 0.7f && p.g < 0.3f && p.b < 0.3f);

    if (isBlood) {

      s.r = 1.0f;
      s.g = 1.0f;
      s.b = 1.0f;
      int texIdx = ((int)(p.x + p.y) % 2);
      r2d.submit(m_bloodTex[texIdx], s);
    } else {

      s.r = p.r;
      s.g = p.g;
      s.b = p.b;
      r2d.submit(m_coinTex.image != VK_NULL_HANDLE ? m_coinTex : m_whiteTex, s);
    }
  }
}

void SceneCoup::emitBloodSplash(float x, float y, float scale) {
  BloodSplash splash;
  splash.x = x;
  splash.y = y;
  splash.scale = scale;
  splash.frameTime = 0.0f;
  splash.currentFrame = 0;
  splash.active = true;
  m_bloodSplashes.push_back(splash);
}

void SceneCoup::emitBloodParticles(float x, float y, int count) {
  for (int i = 0; i < count; ++i) {
    Particle p;
    p.x = x;
    p.y = y;

    float ang = (float)(rand() % 360) * 3.14159f / 180.0f;
    float speed = (float)(rand() % 250 + 80);

    p.vx = cos(ang) * speed;
    p.vy = sin(ang) * speed;

    p.life = 1.2f + (float)(rand() % 80) / 100.0f;
    p.scale = (float)(rand() % 25 + 15);

    p.r = 0.8f;
    p.g = 0.1f;
    p.b = 0.1f;

    m_particles.push_back(p);
  }
}

void SceneCoup::updateBloodSplashes(float dt) {
  const float frameRate = 0.125f;

  for (auto &splash : m_bloodSplashes) {
    if (!splash.active)
      continue;

    splash.frameTime += dt;

    while (splash.frameTime >= frameRate && splash.currentFrame < 4) {
      splash.frameTime -= frameRate;
      splash.currentFrame++;
    }

    if (splash.currentFrame >= 4) {
      splash.active = false;
    }
  }

  std::erase_if(m_bloodSplashes,
                [](const BloodSplash &s) { return !s.active; });
}

void SceneCoup::renderBloodSplashes(Renderer2D &r2d) {
  for (const auto &splash : m_bloodSplashes) {
    if (!splash.active)
      continue;
    if (splash.currentFrame >= 4)
      continue;

    SpriteDraw s{};
    s.x = splash.x - splash.scale * 0.5f;
    s.y = splash.y - splash.scale * 0.5f;
    s.w = splash.scale;
    s.h = splash.scale;

    s.r = 1.0f;
    s.g = 1.0f;
    s.b = 1.0f;

    float frameProgress = (float)splash.currentFrame / 4.0f;
    s.a = 1.0f - frameProgress * 0.3f;

    float pulseScale = 1.0f + frameProgress * 0.3f;
    s.w *= pulseScale;
    s.h *= pulseScale;
    s.x = splash.x - s.w * 0.5f;
    s.y = splash.y - s.h * 0.5f;

    r2d.submit(m_bloodTex[splash.currentFrame], s);
  }
}

void SceneCoup::triggerSwordSlash() {
  m_swordAnim.active = true;
  m_swordAnim.timer = 0.0f;
  m_swordAnim.duration = 0.5f;

  int dir = rand() % 4;
  float w = 2560.0f;
  float h = 1440.0f;

  float pad = 600.0f;

  switch (dir) {
  case 0:
    m_swordAnim.startX = -pad;
    m_swordAnim.startY = -pad;
    m_swordAnim.endX = w + pad;
    m_swordAnim.endY = h + pad;
    m_swordAnim.angle = 0.785f;
    break;
  case 1:
    m_swordAnim.startX = -pad;
    m_swordAnim.startY = h + pad;
    m_swordAnim.endX = w + pad;
    m_swordAnim.endY = -pad;
    m_swordAnim.angle = -0.785f;
    break;
  case 2:
    m_swordAnim.startX = w + pad;
    m_swordAnim.startY = -pad;
    m_swordAnim.endX = -pad;
    m_swordAnim.endY = h + pad;
    m_swordAnim.angle = 2.356f;
    break;
  case 3:
    m_swordAnim.startX = w + pad;
    m_swordAnim.startY = h + pad;
    m_swordAnim.endX = -pad;
    m_swordAnim.endY = -pad;
    m_swordAnim.angle = -2.356f;
    break;
  }
}

void SceneCoup::renderSword(Renderer2D &r2d) {
  if (!m_swordAnim.active)
    return;

  float t = m_swordAnim.timer / m_swordAnim.duration;

  float x = m_swordAnim.startX + (m_swordAnim.endX - m_swordAnim.startX) * t;
  float y = m_swordAnim.startY + (m_swordAnim.endY - m_swordAnim.startY) * t;

  SpriteDraw d{};
  d.x = x;
  d.y = y;

  d.w = 1200.0f;
  d.h = 1200.0f;

  d.rotRad = m_swordAnim.angle - 0.785f;

  d.r = 1.0f;
  d.g = 1.0f;
  d.b = 1.0f;
  d.a = 1.0f;

  r2d.submit(m_swordTex, d);
}
