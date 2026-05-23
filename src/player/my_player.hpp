#pragma once

#include "core/game.hpp"

namespace ttt::my_player
{

  using game::Event;
  using game::IPlayer;
  using game::Point;
  using game::Sign;
  using game::State;

  class MyPlayer : public IPlayer
  {
    Sign m_sign = Sign::NONE;
    const char *m_name;

    // Private helper methods
    Sign OpponentSign() const;
    int count_in_direction(const State &state, int x, int y, int dx, int dy, Sign sign) const;
    bool is_winning_move(const State &state, int x, int y, Sign sign) const;
    void analyze_line_fast(const State &state, int x, int y, int dx, int dy,
                           Sign sign, int &count, int &open_ends) const;
    int count_immediate_wins(const State &state, Sign sign) const;
    int evaluate_cell_for_sign(const State &state, int x, int y, Sign sign) const;
    int evaluate_cell(const State &state, int x, int y) const;
    int evaluate_state(const State &state) const;
    Point find_opponent_best_move(const State &state, Sign opp_sign) const;
    int lookahead_score(const State &state, int x, int y) const;

  public:
    MyPlayer(const char *name) : m_sign(Sign::NONE), m_name(name) {}
    void set_sign(Sign sign) override;
    Point make_move(const State &game) override;
    const char *get_name() const override;
  };

}; // namespace ttt::my_player
