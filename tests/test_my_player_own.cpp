#include "player/my_player.hpp"
#include "core/state.hpp"

#include <iostream>

int main()
{
    using namespace ttt::game;
    using namespace ttt::my_player;

    State::Opts opts;
    opts.rows = 5;
    opts.cols = 5;
    opts.win_len = 3;
    opts.max_moves = 0;

    {
        State st(opts);
        st.process_move(Sign::X, 0, 0);
        st.process_move(Sign::O, 4, 4);
        st.process_move(Sign::X, 1, 0);
        st.process_move(Sign::O, 4, 3);

        ttt::my_player::MyPlayer p("p");
        p.set_sign(Sign::X);
        Point mv = p.make_move(st);
        if (!(mv.x == 2 && mv.y == 0))
        {
            std::cerr << "Immediate-win test failed: got (" << mv.x << "," << mv.y << ")\n";
            return 1;
        }
    }

    {
        State st(opts);
        st.process_move(Sign::X, 4, 4);
        st.process_move(Sign::O, 0, 0);
        st.process_move(Sign::X, 0, 4);
        st.process_move(Sign::O, 1, 0);

        ttt::my_player::MyPlayer p("p");
        p.set_sign(Sign::X);
        Point mv = p.make_move(st);
        if (!(mv.x == 2 && mv.y == 0))
        {
            std::cerr << "Block test failed: got (" << mv.x << "," << mv.y << ")\n";
            return 2;
        }
    }

    std::cout << "All tests passed\n";
    return 0;
}
