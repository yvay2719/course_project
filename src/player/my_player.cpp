#include "my_player.hpp"
#include "core/state.hpp"
#include <cstdlib>
#include <algorithm>
#include <vector>
#include <ctime>
#include <iostream>

namespace ttt::my_player
{

  namespace
  {
    constexpr int SCORE_WIN = 10000000;
    constexpr int SCORE_FOUR_OPEN = 1200000;
    constexpr int SCORE_FOUR_SEMI = 350000;
    constexpr int SCORE_THREE_OPEN = 160000;
    constexpr int SCORE_THREE_SEMI = 40000;
    constexpr int SCORE_TWO_OPEN = 14000;
    constexpr int SCORE_TWO_SEMI = 3500;
    constexpr int SCORE_ONE_OPEN = 1200;
    constexpr int SCORE_DEFAULT = 200;
    constexpr int DIRECTION_COUNT = 4;
    constexpr int BOARD_EDGE_OFFSET = 0;
    constexpr int FIRST_STEP = 1;
    constexpr int MAX_LOOKAHEAD_STEP = 5;
    constexpr int NEIGHBOR_RADIUS = 1;
    constexpr int SCORE_NEIGHBOR_ALLY = 250;
    constexpr int SCORE_NEIGHBOR_ENEMY = 120;
    constexpr int CENTER_BONUS_BASE = 60;
    constexpr int CENTER_BONUS_STEP = 2;
    constexpr int CENTER_BONUS_MULTIPLIER = 5;
    constexpr int EMPTY_SCORE_PENALTY = -1000000000;
    constexpr int WIN_SCORE_BONUS = 1000000000;
    constexpr int FORK_SCORE_BONUS = 500000000;
    constexpr int OPP_WIN_PENALTY = -100000000;
    constexpr int OPP_FORK_PENALTY = -300000000;
    constexpr int BLOCK_FORK_BONUS = 200000;
    constexpr int BLOCK_SINGLE_FORK_BONUS = 1500;
    constexpr int STATIC_FORK_BONUS = 200000;
    constexpr int STATIC_SINGLE_FORK_BONUS = 10000;
    constexpr int OPP_FORK_STATIC_PENALTY = 180000;
    constexpr int OPP_SINGLE_FORK_STATIC_PENALTY = 6000;
    constexpr int LOOKAHEAD_REPLY_LIMIT = 6;
    constexpr int LOOKAHEAD_CANDIDATE_LIMIT = 32;
    constexpr int BLOCK_SCORE_WEIGHT = 4;
    constexpr int BLOCK_SELF_SCORE_WEIGHT = 2;
    constexpr int WIN_LENGTH_FOUR = 4;
    constexpr int WIN_LENGTH_THREE = 3;
    constexpr int WIN_LENGTH_TWO = 2;
    constexpr int OPEN_ENDS_TWO = 2;
    constexpr int OPEN_ENDS_ONE = 1;
    constexpr int EMPTY_SCORE_WEIGHT = 5;
    constexpr int BLOCK_WEIGHT = 5;
    constexpr int ZERO = 0;
    constexpr int ONE = 1;
    constexpr int TWO = 2;
    constexpr int THREE = 3;
    constexpr int FOUR = 4;

    inline bool is_inside(const State &st, int x, int y)
    {
      return x >= BOARD_EDGE_OFFSET && y >= BOARD_EDGE_OFFSET && x < st.get_opts().cols && y < st.get_opts().rows;
    }

    inline std::vector<Point> collect_empty_cells(const State &st)
    {
      std::vector<Point> res;
      for (int y = 0; y < st.get_opts().rows; ++y)
        for (int x = 0; x < st.get_opts().cols; ++x)
          if (st.get_value(x, y) == Sign::NONE)
            res.push_back({x, y});
      return res;
    }
  } // anonymous

  void MyPlayer::set_sign(Sign sign) { m_sign = sign; }
  const char *MyPlayer::get_name() const { return m_name; }

  Sign MyPlayer::OpponentSign() const
  {
    return (m_sign == Sign::X) ? Sign::O : Sign::X;
  }

  int MyPlayer::count_in_direction(const State &state, int x, int y, int dx, int dy, Sign sign) const
  {
    int count = 0;
    for (int step = FIRST_STEP; step <= MAX_LOOKAHEAD_STEP; ++step)
    {
      int nx = x + dx * step;
      int ny = y + dy * step;
      if (nx < BOARD_EDGE_OFFSET || ny < BOARD_EDGE_OFFSET || nx >= state.get_opts().cols || ny >= state.get_opts().rows)
        break;
      Sign cell = state.get_value(nx, ny);
      if (cell == Sign::WALL || cell != sign)
        break;
      count++;
    }
    return count;
  }

  bool MyPlayer::is_winning_move(const State &state, int x, int y, Sign sign) const
  {
    int win_len = state.get_opts().win_len;
    int dirs[DIRECTION_COUNT][2] = {{FIRST_STEP, ZERO}, {ZERO, FIRST_STEP}, {FIRST_STEP, FIRST_STEP}, {FIRST_STEP, -FIRST_STEP}};
    for (int d = ZERO; d < DIRECTION_COUNT; ++d)
    {
      int dx = dirs[d][0];
      int dy = dirs[d][1];
      int pos = count_in_direction(state, x, y, dx, dy, sign);
      int neg = count_in_direction(state, x, y, -dx, -dy, sign);
      if (1 + pos + neg >= win_len)
        return true;
    }
    return false;
  }

  void MyPlayer::analyze_line_fast(const State &state, int x, int y, int dx, int dy,
                                   Sign sign, int &count, int &open_ends) const
  {
    count = 1;
    open_ends = ZERO;
    int cols = state.get_opts().cols;
    int rows = state.get_opts().rows;
    int win_len = state.get_opts().win_len;

    bool blocked_pos = false;
    for (int i = FIRST_STEP; i < win_len; i++)
    {
      int nx = x + dx * i;
      int ny = y + dy * i;
      if (nx < BOARD_EDGE_OFFSET || ny < BOARD_EDGE_OFFSET || nx >= cols || ny >= rows)
      {
        blocked_pos = true;
        break;
      }
      Sign s = state.get_value(nx, ny);
      if (s == sign)
        count++;
      else if (s != Sign::NONE)
      {
        blocked_pos = true;
        break;
      }
      else
        break;
    }

    bool blocked_neg = false;
    for (int i = FIRST_STEP; i < win_len; i++)
    {
      int nx = x - dx * i;
      int ny = y - dy * i;
      if (nx < BOARD_EDGE_OFFSET || ny < BOARD_EDGE_OFFSET || nx >= cols || ny >= rows)
      {
        blocked_neg = true;
        break;
      }
      Sign s = state.get_value(nx, ny);
      if (s == sign)
        count++;
      else if (s != Sign::NONE)
      {
        blocked_neg = true;
        break;
      }
      else
        break;
    }

    if (!blocked_pos)
      open_ends++;
    if (!blocked_neg)
      open_ends++;
  }

  int MyPlayer::count_immediate_wins(const State &state, Sign sign) const
  {
    int wins = 0;
    auto empties = collect_empty_cells(state);
    for (const Point &p : empties)
    {
      if (is_winning_move(state, p.x, p.y, sign))
        ++wins;
    }
    return wins;
  }

  int MyPlayer::evaluate_cell_for_sign(const State &state, int x, int y, Sign sign) const
  {
    int score = 0;
    int dirs[DIRECTION_COUNT][2] = {{FIRST_STEP, ZERO}, {ZERO, FIRST_STEP}, {FIRST_STEP, FIRST_STEP}, {FIRST_STEP, -FIRST_STEP}};
    int win_len = state.get_opts().win_len;

    for (int d = ZERO; d < DIRECTION_COUNT; ++d)
    {
      int count, open_ends;
      analyze_line_fast(state, x, y, dirs[d][0], dirs[d][1], sign, count, open_ends);

      if (count >= win_len)
        score += SCORE_WIN;
      else if (count == WIN_LENGTH_FOUR && open_ends == OPEN_ENDS_TWO)
        score += SCORE_FOUR_OPEN;
      else if (count == WIN_LENGTH_FOUR && open_ends == OPEN_ENDS_ONE)
        score += SCORE_FOUR_SEMI;
      else if (count == WIN_LENGTH_THREE && open_ends == OPEN_ENDS_TWO)
        score += SCORE_THREE_OPEN;
      else if (count == WIN_LENGTH_THREE && open_ends == OPEN_ENDS_ONE)
        score += SCORE_THREE_SEMI;
      else if (count == WIN_LENGTH_TWO && open_ends == OPEN_ENDS_TWO)
        score += SCORE_TWO_OPEN;
      else if (count == WIN_LENGTH_TWO && open_ends == OPEN_ENDS_ONE)
        score += SCORE_TWO_SEMI;
      else if (count == FIRST_STEP && open_ends == OPEN_ENDS_TWO)
        score += SCORE_ONE_OPEN;
      else
        score += SCORE_DEFAULT;
    }

    for (int dy = -NEIGHBOR_RADIUS; dy <= NEIGHBOR_RADIUS; ++dy)
    {
      for (int dx = -NEIGHBOR_RADIUS; dx <= NEIGHBOR_RADIUS; ++dx)
      {
        if (dx == ZERO && dy == ZERO)
          continue;
        int nx = x + dx;
        int ny = y + dy;
        if (nx < BOARD_EDGE_OFFSET || nx >= state.get_opts().cols)
          continue;
        if (ny < BOARD_EDGE_OFFSET || ny >= state.get_opts().rows)
          continue;

        Sign cell = state.get_value(nx, ny);
        if (cell == sign)
          score += SCORE_NEIGHBOR_ALLY;
        else if (cell != Sign::NONE && cell != Sign::WALL)
          score += SCORE_NEIGHBOR_ENEMY;
      }
    }

    int cx = state.get_opts().cols / 2;
    int cy = state.get_opts().rows / 2;
    int dist = abs(x - cx) + abs(y - cy);
    score += std::max(ZERO, CENTER_BONUS_BASE - dist * CENTER_BONUS_STEP) * CENTER_BONUS_MULTIPLIER;

    return score;
  }

  int MyPlayer::evaluate_cell(const State &state, int x, int y) const
  {
    if (state.get_value(x, y) != Sign::NONE)
      return EMPTY_SCORE_PENALTY;

    int my_score = evaluate_cell_for_sign(state, x, y, m_sign);
    int opp_score = evaluate_cell_for_sign(state, x, y, OpponentSign());
    return my_score * BLOCK_WEIGHT + opp_score * FIRST_STEP;
  }

  int MyPlayer::evaluate_state(const State &state) const
  {
    int total = 0;
    for (int y = 0; y < state.get_opts().rows; ++y)
    {
      for (int x = 0; x < state.get_opts().cols; ++x)
      {
        Sign s = state.get_value(x, y);
        if (s == m_sign)
          total += evaluate_cell_for_sign(state, x, y, m_sign);
        else if (s == OpponentSign())
          total -= evaluate_cell_for_sign(state, x, y, OpponentSign());
      }
    }
    return total;
  }

  Point MyPlayer::find_opponent_best_move(const State &state, Sign opp_sign) const
  {
    Point best = {-1, -1};
    int best_score = EMPTY_SCORE_PENALTY;
    auto empties = collect_empty_cells(state);
    for (const Point &p : empties)
    {
      if (is_winning_move(state, p.x, p.y, opp_sign))
        return p;
    }
    for (const Point &p : empties)
    {
      if (is_winning_move(state, p.x, p.y, m_sign))
        return p;
    }
    for (const Point &p : empties)
    {
      int sc = evaluate_cell_for_sign(state, p.x, p.y, opp_sign) * 4 +
               evaluate_cell_for_sign(state, p.x, p.y, m_sign) * 2;
      if (sc > best_score)
      {
        best_score = sc;
        best = p;
      }
    }
    return best;
  }

  int MyPlayer::lookahead_score(const State &state, int x, int y) const
  {
    State copy(state);
    game::MoveResult res = copy.process_move(m_sign, x, y);
    if (game::is_dq(res))
      return EMPTY_SCORE_PENALTY;
    if (res == game::MoveResult::WIN)
      return WIN_SCORE_BONUS;
    if (res != game::MoveResult::OK && res != game::MoveResult::DRAW)
      return evaluate_state(copy);

    int fork_now = count_immediate_wins(copy, m_sign);
    if (fork_now >= TWO)
      return FORK_SCORE_BONUS;

    Sign opp = OpponentSign();
    Point opp_move = find_opponent_best_move(copy, opp);
    if (opp_move.x == -FIRST_STEP)
      return evaluate_state(copy);

    State copy2(copy);
    game::MoveResult res2 = copy2.process_move(opp, opp_move.x, opp_move.y);
    if (game::is_dq(res2))
      return evaluate_state(copy);
    if (res2 == game::MoveResult::WIN && copy2.get_winner() == opp)
      return OPP_WIN_PENALTY;

    int opp_fork = count_immediate_wins(copy2, opp);
    if (opp_fork >= TWO)
      return OPP_FORK_PENALTY;

    struct Candidate
    {
      Point pt;
      int score;
    };

    std::vector<Candidate> replies;
    for (const Point &p : collect_empty_cells(copy2))
    {
      replies.push_back({{p.x, p.y}, evaluate_cell(copy2, p.x, p.y)});
    }

    if (replies.empty())
      return evaluate_state(copy2);

    std::sort(replies.begin(), replies.end(),
              [](const Candidate &a, const Candidate &b)
              {
                return a.score > b.score;
              });

    int reply_limit = std::min(LOOKAHEAD_REPLY_LIMIT, (int)replies.size());
    int best_reply_score = EMPTY_SCORE_PENALTY;
    for (int i = ZERO; i < reply_limit; ++i)
    {
      State copy3(copy2);
      game::MoveResult reply_result = copy3.process_move(m_sign, replies[i].pt.x, replies[i].pt.y);
      if (game::is_dq(reply_result))
        continue;
      if (reply_result == game::MoveResult::WIN)
        return WIN_SCORE_BONUS;

      best_reply_score = std::max(best_reply_score, evaluate_state(copy3));
    }

    if (best_reply_score == EMPTY_SCORE_PENALTY)
      return evaluate_state(copy2);

    if (fork_now == FIRST_STEP)
      best_reply_score += BLOCK_SINGLE_FORK_BONUS;

    return best_reply_score;
  }

  Point MyPlayer::make_move(const State &state)
  {
    int cols = state.get_opts().cols;
    int rows = state.get_opts().rows;
    Sign opp = OpponentSign();

    for (int y = ZERO; y < rows; ++y)
    {
      for (int x = ZERO; x < cols; ++x)
      {
        if (state.get_value(x, y) != Sign::NONE)
          continue;
        if (is_winning_move(state, x, y, m_sign))
          return {x, y};
      }
    }
    auto empties = collect_empty_cells(state);

    std::vector<Point> blocks;
    int best_block_score = EMPTY_SCORE_PENALTY;
    Point best_block = {-FIRST_STEP, -FIRST_STEP};
    for (const Point &p : empties)
    {
      if (is_winning_move(state, p.x, p.y, opp))
      {
        int block_score = evaluate_cell_for_sign(state, p.x, p.y, m_sign);
        State after_block(state);
        after_block.process_move(m_sign, p.x, p.y);
        int fork_count = count_immediate_wins(after_block, m_sign);
        if (fork_count >= TWO)
          block_score += BLOCK_FORK_BONUS;
        else if (fork_count == FIRST_STEP)
          block_score += BLOCK_SINGLE_FORK_BONUS;

        if (block_score > best_block_score)
        {
          best_block_score = block_score;
          best_block = p;
        }
        blocks.push_back(p);
      }
    }
    if (!blocks.empty())
      return best_block;

    struct Candidate
    {
      Point pt;
      int static_score;
      int lookahead_score;
    };
    std::vector<Candidate> candidates;
    for (const Point &p : empties)
    {
      int sc = evaluate_cell(state, p.x, p.y);
      State after_move(state);
      after_move.process_move(m_sign, p.x, p.y);
      int fork_count = count_immediate_wins(after_move, m_sign);
      if (fork_count >= TWO)
        sc += STATIC_FORK_BONUS;
      else if (fork_count == FIRST_STEP)
        sc += STATIC_SINGLE_FORK_BONUS;
      int opp_fork_count = count_immediate_wins(after_move, opp);
      if (opp_fork_count >= TWO)
        sc -= OPP_FORK_STATIC_PENALTY;
      else if (opp_fork_count == FIRST_STEP)
        sc -= OPP_SINGLE_FORK_STATIC_PENALTY;
      candidates.push_back({p, sc, 0});
    }

    if (candidates.empty())
    {
      for (int y = ZERO; y < rows; ++y)
        for (int x = ZERO; x < cols; ++x)
          if (state.get_value(x, y) == Sign::NONE)
            return {x, y};
      return {ZERO, ZERO};
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const Candidate &a, const Candidate &b)
              { return a.static_score > b.static_score; });

    int num_lookahead = std::min(LOOKAHEAD_CANDIDATE_LIMIT, (int)candidates.size());
    for (int i = ZERO; i < num_lookahead; ++i)
      candidates[i].lookahead_score = lookahead_score(state, candidates[i].pt.x, candidates[i].pt.y);

    std::sort(candidates.begin(), candidates.begin() + num_lookahead,
              [](const Candidate &a, const Candidate &b)
              {
                if (a.lookahead_score != b.lookahead_score)
                  return a.lookahead_score > b.lookahead_score;
                return a.static_score > b.static_score;
              });

    Point best_move = candidates[0].pt;
    int best_score = candidates[0].lookahead_score;
    std::vector<Point> best_moves;
    for (int i = ZERO; i < num_lookahead; ++i)
    {
      if (candidates[i].lookahead_score == best_score)
        best_moves.push_back(candidates[i].pt);
      else
        break;
    }

    if (best_moves.size() > 1)
    {
      int idx = std::rand() % best_moves.size();
      return best_moves[idx];
    }

    return best_move;
  }

}; // namespace ttt::my_player
