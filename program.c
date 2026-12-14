#include <ncurses.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#define WIDTH 80
#define HEIGHT 24
#define MAX_ENEMIES 50
#define MAX_BULLETS 20
#define MAX_ENEMY_BULLETS 30
#define MAX_STARS 150
#define MAX_PARTICLES 100
#define MAX_NAME 50
typedef struct {
    int x;
    int y;
    int lives;
    int score;
    char name[MAX_NAME];
} Player;
typedef struct {
    int x, y;
    int active;
    int type;
} Enemy;
typedef struct {
    int x, y;
    int active;
} Bullet;
typedef struct {
    int x, y;
    int brightness;
    int speed;
} Star;
typedef struct {
    float x, y;
    float vx, vy;
    int life;
    int active;
    char symbol;
} Particle;

typedef struct {
    Player player;
    Enemy enemies[MAX_ENEMIES];
    Bullet bullets[MAX_BULLETS];
    Bullet enemy_bullets[MAX_ENEMY_BULLETS];
    Star stars[MAX_STARS];
    Particle particles[MAX_PARTICLES];
    int level;
    int game_over;
    int paused;
    int enemy_direction;
    int enemy_speed;
    int frame_count;
    char highscore_file[100];
    int enemies_killed_this_level;
    int total_enemies_this_level;
} GameState;
void init_game(GameState *game);
void init_colors();
void init_level(GameState *game);
void init_stars(GameState *game);
void init_particles(GameState *game);
void draw_game(GameState *game);
void draw_player(GameState *game);
void draw_enemies(GameState *game);
void draw_bullets(GameState *game);
void draw_stars(GameState *game);
void draw_particles(GameState *game);
void draw_ui(GameState *game);
void draw_box(int y, int x, int h, int w, int color);
void update_game(GameState *game);
void move_player(GameState *game, int direction);
void shoot_bullet(GameState *game);
void update_bullets(GameState *game);
void update_enemies(GameState *game);
void update_enemy_bullets(GameState *game);
void update_stars(GameState *game);
void update_particles(GameState *game);
void check_collisions(GameState *game);
void create_explosion(GameState *game, int x, int y);
void save_highscore(GameState *game);
void load_highscores(GameState *game);
void show_menu(GameState *game);
void show_game_over(GameState *game);
void show_pause_screen(GameState *game);
void draw_title();
void parse_arguments(int argc, char *argv[], GameState *game);
void cleanup();
void init_particles(GameState *game) {
    int i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        game->particles[i].active = 0;
    }
}
void init_game(GameState *game) {
    game->player.x = WIDTH / 2;
    game->player.y = HEIGHT - 3;
    game->player.lives = 3;
    game->player.score = 0;
    game->game_over = 0;
    game->paused = 0;
    game->level = 1;
    game->frame_count = 0;
    game->enemy_direction = 1;
    game->enemy_speed = 10;
    game->enemies_killed_this_level = 0;
    game->total_enemies_this_level = 0;
    strcpy(game->highscore_file, "highscores.txt");
    int i;
    for (i = 0; i < MAX_BULLETS; i++) {
        game->bullets[i].active = 0;
    }
    for (i = 0; i < MAX_ENEMY_BULLETS; i++) {
        game->enemy_bullets[i].active = 0;
    }
    init_stars(game);
    init_particles(game);
    init_level(game);
}
void init_colors() {
    if (has_colors()) {
        start_color();
        init_pair(1, COLOR_CYAN, COLOR_BLACK);
        init_pair(2, COLOR_RED, COLOR_BLACK);
        init_pair(3, COLOR_YELLOW, COLOR_BLACK);
        init_pair(4, COLOR_MAGENTA, COLOR_BLACK);
        init_pair(5, COLOR_GREEN, COLOR_BLACK);
        init_pair(6, COLOR_RED, COLOR_BLACK);
        init_pair(7, COLOR_WHITE, COLOR_BLACK);
        init_pair(8, COLOR_BLACK, COLOR_RED);
        init_pair(9, COLOR_GREEN, COLOR_BLACK);
        init_pair(10, COLOR_YELLOW, COLOR_BLACK);
    }
}
void init_level(GameState *game) {
    int enemy_count = 10 + (game->level * 5);
    if (enemy_count > MAX_ENEMIES) {
        enemy_count = MAX_ENEMIES;
    }
    game->total_enemies_this_level = enemy_count;
    game->enemies_killed_this_level = 0;
    game->enemy_speed = 10 - game->level;
    if (game->enemy_speed < 2) {
        game->enemy_speed = 2;
    }
    int rows = 3 + (game->level / 2);
    if (rows > 5) {
        rows = 5;
    }
    int cols = enemy_count / rows;
    int idx = 0;
    int r, c;
    for (r = 0; r < rows && idx < enemy_count; r++) {
        for (c = 0; c < cols && idx < enemy_count; c++) {
            game->enemies[idx].x = 10 + c * 6;
            game->enemies[idx].y = 2 + r * 2;
            game->enemies[idx].active = 1;
            game->enemies[idx].type = r % 3;
            idx++;
        }
    }
    int i;
    for (i = idx; i < MAX_ENEMIES; i++) {
        game->enemies[i].active = 0;
    }
    game->enemy_direction = 1;
}
void init_stars(GameState *game) {
    int i;
    for (i = 0; i < MAX_STARS; i++) {
        game->stars[i].x = rand() % WIDTH;
        game->stars[i].y = rand() % HEIGHT;
        game->stars[i].brightness = rand() % 3;
        game->stars[i].speed = 1 + (rand() % 3);
    }
}
void draw_box(int y, int x, int h, int w, int color) {
    attron(COLOR_PAIR(color));
    mvaddch(y, x, '+');
    int i;
    for (i = 1; i < w - 1; i++) {
        mvaddch(y, x + i, '-');
    }
    mvaddch(y, x + w - 1, '+');
    for (i = 1; i < h - 1; i++) {
        mvaddch(y + i, x, '|');
        mvaddch(y + i, x + w - 1, '|');
    }
    mvaddch(y + h - 1, x, '+');
    for (i = 1; i < w - 1; i++) {
        mvaddch(y + h - 1, x + i, '-');
    }
    mvaddch(y + h - 1, x + w - 1, '+');
    attroff(COLOR_PAIR(color));
}
void draw_title() {
    attron(COLOR_PAIR(9) | A_BOLD);
    mvprintw(3, WIDTH/2 - 20, " _______ _______ _______ _______ _______ ");
    mvprintw(4, WIDTH/2 - 20, "|  _____|       |   _   |       |       |");
    mvprintw(5, WIDTH/2 - 20, "| |_____    |   |  |_|  |    ___|_     _|");
    mvprintw(6, WIDTH/2 - 20, "|_____  |   |   |       |   |___  |   |  ");
    mvprintw(7, WIDTH/2 - 20, " _____| |   |   |   _   |    ___| |   |  ");
    mvprintw(8, WIDTH/2 - 20, "|_______|_______|__| |__|_______| |___|  ");
    attroff(COLOR_PAIR(9) | A_BOLD);
    attron(COLOR_PAIR(3) | A_BOLD);
    mvprintw(10, WIDTH/2 - 10, "I N V A D E R S");
    attroff(COLOR_PAIR(3) | A_BOLD);
}
void draw_stars(GameState *game) {
    int i;
    for (i = 0; i < MAX_STARS; i++) {
        if (game->stars[i].brightness == 0) {
            attron(COLOR_PAIR(7) | A_DIM);
        } else if (game->stars[i].brightness == 1) {
            attron(COLOR_PAIR(7));
        } else {
            attron(COLOR_PAIR(7) | A_BOLD);
        }
        int parallax_offset = game->stars[i].brightness;
        int draw_frame = (game->frame_count + parallax_offset * 3) % (game->stars[i].speed + 2);
        if (draw_frame == 0) {
            char star_char;
            int blink = (game->frame_count / (game->stars[i].brightness + 5)) % 2;
            if (game->stars[i].brightness == 0) {
                star_char = '.';
            } else if (game->stars[i].brightness == 1) {
                star_char = blink ? '*' : '.';
            } else {
                star_char = '*';
            }
            mvaddch(game->stars[i].y, game->stars[i].x, star_char);
        }
        attroff(COLOR_PAIR(7) | A_BOLD | A_DIM);
    }
}
void draw_player(GameState *game) {
    attron(COLOR_PAIR(1) | A_BOLD);
    mvprintw(game->player.y, game->player.x - 1, "<A>");
    attroff(COLOR_PAIR(1) | A_BOLD);
}
void draw_enemies(GameState *game) {
    int i;
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (game->enemies[i].active) {
            int color = 2 + game->enemies[i].type;
            attron(COLOR_PAIR(color));
            char enemy_char;
            int anim = (game->frame_count / 10) % 2;
            if (game->enemies[i].type == 0) {
                enemy_char = anim ? 'W' : 'w';
            } else if (game->enemies[i].type == 1) {
                enemy_char = anim ? 'M' : 'm';
            } else if (game->enemies[i].type == 2) {
                enemy_char = anim ? 'H' : 'h';
            } else {
                enemy_char = 'X';
            }
            mvaddch(game->enemies[i].y, game->enemies[i].x, enemy_char);
            attroff(COLOR_PAIR(color));
        }
    }
}
void draw_bullets(GameState *game) {
    attron(COLOR_PAIR(5) | A_BOLD);
    int i;
    for (i = 0; i < MAX_BULLETS; i++) {
        if (game->bullets[i].active) {
            mvaddch(game->bullets[i].y, game->bullets[i].x, '^');
        }
    }
    attroff(COLOR_PAIR(5) | A_BOLD);
    attron(COLOR_PAIR(6) | A_BOLD);
    for (i = 0; i < MAX_ENEMY_BULLETS; i++) {
        if (game->enemy_bullets[i].active) {
            mvaddch(game->enemy_bullets[i].y, game->enemy_bullets[i].x, 'v');
        }
    }
    attroff(COLOR_PAIR(6) | A_BOLD);
}
void draw_particles(GameState *game) {
    attron(COLOR_PAIR(10));
    int i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        if (game->particles[i].active && game->particles[i].life > 0) {
            mvaddch((int)game->particles[i].y, (int)game->particles[i].x, game->particles[i].symbol);
        }
    }
    attroff(COLOR_PAIR(10));
}
void draw_ui(GameState *game) {
    attron(COLOR_PAIR(9) | A_BOLD);
    mvprintw(0, 2, "> %s", game->player.name);
    int score_x = WIDTH/2 - 10;
    mvprintw(0, score_x, "SCORE: %06d", game->player.score);
    mvprintw(0, WIDTH - 15, "LEVEL: %02d", game->level);
    attroff(COLOR_PAIR(9) | A_BOLD);
    if (game->player.lives <= 1) {
        attron(COLOR_PAIR(8) | A_BOLD | A_BLINK);
    } else {
        attron(COLOR_PAIR(2) | A_BOLD);
    }
    mvprintw(1, 2, "LIVES: ");
    int i;
    for (i = 0; i < game->player.lives; i++) {
        addch('<');
        addch('3');
        addch(' ');
    }
    attroff(COLOR_PAIR(8) | A_BOLD | A_BLINK);
    attroff(COLOR_PAIR(2) | A_BOLD);
    attron(COLOR_PAIR(9));
    int progress_width = 30;
    int progress;
    if (game->total_enemies_this_level > 0) {
        progress = (game->enemies_killed_this_level * progress_width) / game->total_enemies_this_level;
    } else {
        progress = 0;
    }
    mvprintw(1, WIDTH/2 - 15, "PROGRESS: [");
    for (i = 0; i < progress_width; i++) {
        if (i < progress) {
            attron(COLOR_PAIR(5) | A_BOLD);
            addch('#');
            attroff(COLOR_PAIR(5) | A_BOLD);
        } else {
            addch('.');
        }
    }
    attron(COLOR_PAIR(9));
    addch(']');
    attroff(COLOR_PAIR(9));
    attron(COLOR_PAIR(7) | A_DIM);
    mvprintw(HEIGHT - 1, 2, "A/D/Arrows: Move  |  SPACE/W: Fire  |  P: Pause  |  Q: Quit");
    attroff(COLOR_PAIR(7) | A_DIM);
    if (game->paused) {
        show_pause_screen(game);
    }
}
void draw_game(GameState *game) {
    erase();
    draw_stars(game);
    draw_particles(game);
    draw_bullets(game);
    draw_enemies(game);
    draw_player(game);
    draw_ui(game);
    refresh();
}
void move_player(GameState *game, int direction) {
    game->player.x += direction * 2;
    if (game->player.x < 2) {
        game->player.x = 2;
    }
    if (game->player.x > WIDTH - 3) {
        game->player.x = WIDTH - 3;
    }
}
void shoot_bullet(GameState *game) {
    int i;
    for (i = 0; i < MAX_BULLETS; i++) {
        if (!game->bullets[i].active) {
            game->bullets[i].x = game->player.x;
            game->bullets[i].y = game->player.y - 2;
            game->bullets[i].active = 1;
            break;
        }
    }
}
void update_bullets(GameState *game) {
    int i;
    for (i = 0; i < MAX_BULLETS; i++) {
        if (game->bullets[i].active) {
            game->bullets[i].y -= 2;
            if (game->bullets[i].y < 1) {
                game->bullets[i].active = 0;
            }
        }
    }
}
void update_enemy_bullets(GameState *game) {
    int i, j;
    for (i = 0; i < MAX_ENEMY_BULLETS; i++) {
        if (game->enemy_bullets[i].active) {
            if (game->frame_count % 2 == 0) {
                game->enemy_bullets[i].y++;
            }
            if (game->enemy_bullets[i].y >= HEIGHT - 1) {
                game->enemy_bullets[i].active = 0;
            }
        }
    }
    if (rand() % 30 == 0) {
        for (i = 0; i < MAX_ENEMIES; i++) {
            if (game->enemies[i].active && rand() % 10 == 0) {
                for (j = 0; j < MAX_ENEMY_BULLETS; j++) {
                    if (!game->enemy_bullets[j].active) {
                        game->enemy_bullets[j].x = game->enemies[i].x;
                        game->enemy_bullets[j].y = game->enemies[i].y + 1;
                        game->enemy_bullets[j].active = 1;
                        break;
                    }
                }
                break;
            }
        }
    }
}
void update_stars(GameState *game) {
    int i;
    for (i = 0; i < MAX_STARS; i++) {
            if (game->frame_count % game->stars[i].speed == 0) {
            game->stars[i].y++;
            if (game->stars[i].y >= HEIGHT) {
                game->stars[i].y = 0;
                game->stars[i].x = rand() % WIDTH;
            }
        }
    }
}
void create_explosion(GameState *game, int x, int y) {
    int particle_count = 8 + rand() % 8;
    int created = 0;
    int i;
    for (i = 0; i < MAX_PARTICLES && created < particle_count; i++) {
        if (!game->particles[i].active) {
            game->particles[i].x = x;
            game->particles[i].y = y;
            float angle = (rand() % 360) * 3.14159f / 180.0f;
            float speed = 0.5f + (rand() % 10) / 10.0f;
            game->particles[i].vx = cos(angle) * speed;
            game->particles[i].vy = sin(angle) * speed;
            game->particles[i].life = 10 + rand() % 10;
            game->particles[i].active = 1;
            char symbols[] = {'*', '+', 'x', '.'};
            game->particles[i].symbol = symbols[rand() % 4];
            created++;
        }
    }
}
void update_particles(GameState *game) {
    int i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        if (game->particles[i].active) {
            game->particles[i].x += game->particles[i].vx;
            game->particles[i].y += game->particles[i].vy;
            game->particles[i].life--;
            if (game->particles[i].life <= 0 ||
                game->particles[i].x < 0 || game->particles[i].x >= WIDTH ||
                game->particles[i].y < 0 || game->particles[i].y >= HEIGHT) {
                game->particles[i].active = 0;
            }
        }
    }
}
void update_enemies(GameState *game) {
    if (game->frame_count % game->enemy_speed != 0) {
        return;
    }
    int should_move_down = 0;
    int i;
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (game->enemies[i].active) {
            if (game->enemies[i].x <= 2 && game->enemy_direction == -1) {
                should_move_down = 1;
                game->enemy_direction = 1;
                break;
            }
            if (game->enemies[i].x >= WIDTH - 3 && game->enemy_direction == 1) {
                should_move_down = 1;
                game->enemy_direction = -1;
                break;
            }
        }
    }
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (game->enemies[i].active) {
            if (should_move_down) {
                game->enemies[i].y++;
                if (game->enemies[i].y >= game->player.y - 1) {
                    game->game_over = 1;
                }
            } else {
                game->enemies[i].x += game->enemy_direction;
            }
        }
    }
}
void check_collisions(GameState *game) {
    int i, j;
    for (i = 0; i < MAX_BULLETS; i++) {
        if (game->bullets[i].active) {
            for (j = 0; j < MAX_ENEMIES; j++) {
                if (game->enemies[j].active) {
                    if (game->bullets[i].x == game->enemies[j].x &&
                        (game->bullets[i].y == game->enemies[j].y ||
                         game->bullets[i].y == game->enemies[j].y - 1 ||
                         game->bullets[i].y == game->enemies[j].y + 1)) {
                        game->bullets[i].active = 0;
                        game->enemies[j].active = 0;
                        game->player.score += (game->enemies[j].type + 1) * 10;
                        game->enemies_killed_this_level++;
                        create_explosion(game, game->enemies[j].x, game->enemies[j].y);
                    }
                }
            }
        }
    }
    for (i = 0; i < MAX_ENEMY_BULLETS; i++) {
        if (game->enemy_bullets[i].active) {
            int dx = abs(game->enemy_bullets[i].x - game->player.x);
            int dy = abs(game->enemy_bullets[i].y - game->player.y);
            if (dx <= 3 && dy <= 3) {
                game->enemy_bullets[i].active = 0;
                game->player.lives--;
                create_explosion(game, game->player.x, game->player.y);
                if (game->player.lives <= 0) {
                    game->game_over = 1;
                }
            }
        }
    }
    int enemies_alive = 0;
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (game->enemies[i].active) {
            enemies_alive++;
        }
    }
    if (enemies_alive == 0) {
        game->level++;
        game->player.score += game->level * 100;
        init_level(game);
    }
}
void update_game(GameState *game) {
    if (game->paused || game->game_over) {
        return;
    }
    game->frame_count++;
    update_stars(game);
    update_particles(game);
    update_bullets(game);
    update_enemy_bullets(game);
    update_enemies(game);
    check_collisions(game);
}
void save_highscore(GameState *game) {
    FILE *file = fopen(game->highscore_file, "a");
    if (file) {
        time_t now = time(NULL);
        fprintf(file, "%s,%d,%d,%s",
                game->player.name,
                game->player.score,
                game->level,
                ctime(&now));
        fclose(file);
    }
}
void load_highscores(GameState *game) {
    FILE *file = fopen(game->highscore_file, "r");
    if (file) {
        clear();
        attron(COLOR_PAIR(3) | A_BOLD);
        draw_box(1, WIDTH/2 - 25, 3, 50, 3);
        mvprintw(2, WIDTH/2 - 10, "| HIGH SCORES |");
        attroff(COLOR_PAIR(3) | A_BOLD);
        attron(COLOR_PAIR(9) | A_BOLD);
        mvprintw(5, 10, "PLAYER");
        mvprintw(5, 35, "SCORE");
        mvprintw(5, 50, "LEVEL");
        mvprintw(5, 65, "DATE");
        attroff(COLOR_PAIR(9) | A_BOLD);
        attron(COLOR_PAIR(7));
        int i;
        for (i = 10; i < WIDTH - 10; i++) {
            mvaddch(6, i, '-');
        }
        attroff(COLOR_PAIR(7));
        char line[256];
        int row = 7;
        int count = 0;
        while (fgets(line, sizeof(line), file) && row < HEIGHT - 3) {
            char name[MAX_NAME];
            int score, lv;
            if (sscanf(line, "%[^,],%d,%d", name, &score, &lv) == 3) {
                if (count % 2 == 0) {
                    attron(COLOR_PAIR(9));
                } else {
                    attron(COLOR_PAIR(7));
                }
                mvprintw(row, 10, "%s", name);
                mvprintw(row, 35, "%d", score);
                mvprintw(row, 50, "%d", lv);
                char *date_str = line;
                int comma_count = 0;
                while (*date_str && comma_count < 3) {
                    if (*date_str == ',') comma_count++;
                    date_str++;
                }
                if (comma_count == 3) {
                    date_str[strcspn(date_str, "\n")] = 0;
                    mvprintw(row, 65, "%.10s", date_str);
                }
                attroff(COLOR_PAIR(9));
                attroff(COLOR_PAIR(7));
                row++;
                count++;
            }
        }
        fclose(file);
        if (count == 0) {
            attron(COLOR_PAIR(7));
            mvprintw(HEIGHT/2, WIDTH/2 - 15, "No highscores yet! Be the first!");
            attroff(COLOR_PAIR(7));
        }
        attron(COLOR_PAIR(3));
        mvprintw(HEIGHT - 2, WIDTH/2 - 20, "Press any key to return to menu...");
        attroff(COLOR_PAIR(3));
        refresh();
        nodelay(stdscr, FALSE);
        getch();
        nodelay(stdscr, TRUE);
    } else {
        clear();
        attron(COLOR_PAIR(2));
        mvprintw(HEIGHT/2, WIDTH/2 - 20, "No highscore file found!");
        mvprintw(HEIGHT/2 + 1, WIDTH/2 - 20, "Play a game to create one.");
        attroff(COLOR_PAIR(2));
        mvprintw(HEIGHT - 2, WIDTH/2 - 15, "Press any key to continue...");
        refresh();
        nodelay(stdscr, FALSE);
        getch();
        nodelay(stdscr, TRUE);
    }
}
void show_pause_screen(GameState *game) {
    draw_box(HEIGHT/2 - 3, WIDTH/2 - 15, 7, 30, 3);
    attron(COLOR_PAIR(3) | A_BOLD | A_BLINK);
    mvprintw(HEIGHT/2 - 1, WIDTH/2 - 6, "| PAUSED |");
    attroff(COLOR_PAIR(3) | A_BOLD | A_BLINK);
    attron(COLOR_PAIR(7));
    mvprintw(HEIGHT/2 + 1, WIDTH/2 - 12, "Press P to continue");
    mvprintw(HEIGHT/2 + 2, WIDTH/2 - 12, "Press Q to quit");
    attroff(COLOR_PAIR(7));
}
void show_menu(GameState *game) {
    erase();
    draw_stars(game);
    draw_title();
    draw_box(11, WIDTH/2 - 22, 10, 44, 9);
    attron(COLOR_PAIR(1) | A_BOLD);
    mvprintw(13, WIDTH/2 - 10, "  >  NEW GAME");
    attroff(COLOR_PAIR(1) | A_BOLD);
    attron(COLOR_PAIR(9) | A_BOLD);
    mvprintw(14, WIDTH/2 - 10, "     HIGH SCORES");
    mvprintw(15, WIDTH/2 - 10, "     QUIT");
    attroff(COLOR_PAIR(9) | A_BOLD);
    attron(COLOR_PAIR(7));
    mvprintw(17, WIDTH/2 - 18, "Select option: 1, 2, or 3");
    attroff(COLOR_PAIR(7));
    draw_box(19, WIDTH/2 - 32, 4, 64, 7);
    attron(COLOR_PAIR(7) | A_BOLD);
    mvprintw(20, WIDTH/2 - 24, "CONTROLS");
    attroff(COLOR_PAIR(7) | A_BOLD);
    attron(COLOR_PAIR(7));
    mvprintw(21, WIDTH/2 - 30, "  Movement:  <- ->  or  A D");
    mvprintw(22, WIDTH/2 - 30, "  Fire:      SPACE  or  W");
    mvprintw(23, WIDTH/2 - 30, "  Pause:     P  |  Quit:  Q");
    attroff(COLOR_PAIR(7));
    attron(COLOR_PAIR(7) | A_DIM);
    mvprintw(HEIGHT - 2, WIDTH/2 - 18, "Space Invaders v1.0 - 2025");
    attroff(COLOR_PAIR(7) | A_DIM);
    refresh();
}
void show_game_over(GameState *game) {
    clear();
    if (game->player.lives <= 0) {
        attron(COLOR_PAIR(2) | A_BOLD);
        draw_box(HEIGHT/2 - 8, WIDTH/2 - 20, 3, 40, 2);
        mvprintw(HEIGHT/2 - 7, WIDTH/2 - 9, "| GAME OVER |");
        attroff(COLOR_PAIR(2) | A_BOLD);
    } else {
        attron(COLOR_PAIR(3) | A_BOLD);
        draw_box(HEIGHT/2 - 8, WIDTH/2 - 20, 3, 40, 3);
        mvprintw(HEIGHT/2 - 7, WIDTH/2 - 9, "|  YOU QUIT  |");
        attroff(COLOR_PAIR(3) | A_BOLD);
    }
    draw_box(HEIGHT/2 - 4, WIDTH/2 - 25, 10, 50, 9);
    attron(COLOR_PAIR(9) | A_BOLD);
    mvprintw(HEIGHT/2 - 2, WIDTH/2 - 20, "Player: %s", game->player.name);
    mvprintw(HEIGHT/2, WIDTH/2 - 20, "Final Score: %d", game->player.score);
    mvprintw(HEIGHT/2 + 1, WIDTH/2 - 20, "Level Reached: %d", game->level);
    mvprintw(HEIGHT/2 + 2, WIDTH/2 - 20, "Enemies Killed: %d", game->enemies_killed_this_level);
    attroff(COLOR_PAIR(9) | A_BOLD);
    attron(COLOR_PAIR(7));
    mvprintw(HEIGHT/2 + 4, WIDTH/2 - 20, "Press any key to return to menu...");
    attroff(COLOR_PAIR(7));
    refresh();
    save_highscore(game);
    nodelay(stdscr, FALSE);
    getch();
    nodelay(stdscr, TRUE);
}
void parse_arguments(int argc, char *argv[], GameState *game) {
    strcpy(game->player.name, "Player");
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--name") == 0 || strcmp(argv[i], "-n") == 0) {
            if (i + 1 < argc) {
                strncpy(game->player.name, argv[i + 1], MAX_NAME - 1);
                game->player.name[MAX_NAME - 1] = '\0';
                i++;
            }
        }
        else if (strcmp(argv[i], "--level") == 0 || strcmp(argv[i], "-l") == 0) {
            if (i + 1 < argc) {
                game->level = atoi(argv[i + 1]);
                if (game->level < 1) game->level = 1;
                if (game->level > 10) game->level = 10;
                i++;
            }
        }
        else if (strcmp(argv[i], "--file") == 0 || strcmp(argv[i], "-f") == 0) {
            if (i + 1 < argc) {
                strncpy(game->highscore_file, argv[i + 1], 99);
                game->highscore_file[99] = '\0';
                i++;
            }
        }
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("\n+==========================================================+\n");
            printf("|          SPACE INVADERS - Console Game                |\n");
            printf("+==========================================================+\n\n");
            printf("Usage: %s [options]\n\n", argv[0]);
            printf("Options:\n");
            printf("  -n, --name <name>     Set player name (default: Player)\n");
            printf("  -l, --level <1-10>    Start at specific level (default: 1)\n");
            printf("  -f, --file <path>     Set highscore file path (default: highscores.txt)\n");
            printf("  -h, --help            Show this help message\n\n");
            printf("Examples:\n");
            printf("  %s --name \"John\" --level 3\n", argv[0]);
            printf("  %s -n Alex -f /tmp/scores.txt\n\n", argv[0]);
            printf("Controls:\n");
            printf("  ← →     Move left/right\n");
            printf("  SPACE   Fire\n");
            printf("  P       Pause\n");
            printf("  Q       Quit\n\n");
            exit(0);
        }
    }
}
void cleanup() {
    endwin();
}
int main(int argc, char *argv[]) {
    GameState game;
    srand(time(NULL));
    parse_arguments(argc, argv, &game);
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);
    curs_set(0);
    init_colors();
    int running = 1;
    int in_menu = 1;
    while (running) {
        if (in_menu) {
            show_menu(&game);
            nodelay(stdscr, FALSE);
            int ch = getch();
            nodelay(stdscr, TRUE);
            if (ch == '1') {
                init_game(&game);
                in_menu = 0;
                game.game_over = 0;
            }
            else if (ch == '2') {
                load_highscores(&game);
            }
            else if (ch == '3' || ch == 'q' || ch == 'Q') {
                running = 0;
            }
            game.frame_count++;
        } else {
            if (!game.paused && !game.game_over) {
                int ch = getch();
                if (ch == KEY_LEFT || ch == 'a' || ch == 'A') {
                    move_player(&game, -1);
                }
                if (ch == KEY_RIGHT || ch == 'd' || ch == 'D') {
                    move_player(&game, 1);
                }
                if (ch == ' ' || ch == 'w' || ch == 'W') {
                    shoot_bullet(&game);
                }
                if (ch == 'q' || ch == 'Q') {
                    game.game_over = 1;
                }
                if (ch == 'p' || ch == 'P') {
                    game.paused = !game.paused;
                }
            } else {
                int ch = getch();
                if (ch == 'q' || ch == 'Q') {
                    game.game_over = 1;
                }
                if (ch == 'p' || ch == 'P') {
                    game.paused = !game.paused;
                }
            }
            update_game(&game);
            draw_game(&game);
            if (game.game_over) {
                show_game_over(&game);
                in_menu = 1;
            }
            usleep(30000);
        }
    }
    cleanup();
    printf("\n");
    printf("+==========================================================+\n");
    printf("|          Thanks for playing SPACE INVADERS!           |\n");
    printf("+==========================================================+\n");
    printf("\n");
    return 0;
}