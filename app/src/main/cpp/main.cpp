#include <raymob.h>
#include <raymath.h>

#pragma push_macro("PI")
#undef PI

#include <colorm.h>

#pragma pop_macro("PI")

#include <vector>
#include <iostream>
#include <algorithm>

#define RAYGUI_IMPLEMENTATION
#include <raygui.h>

struct Cell
{
    float x;
    float y;
    Color color;
};
std::vector<Cell> cells;

bool operator != (const Color& a, const Color& b)
{
    return (a.r != b.r && a.g != b.g && a.b != b.b);
}

struct OKLab
{
    float L;
    float a;
    float b;
};

void SetCellsNewColor(Cell*& chosen_cell)
{
    // Sets color
    Color new_color = Color
    {
        (unsigned char)GetRandomValue(0, 215),
        (unsigned char)GetRandomValue(0, 215),
        (unsigned char)GetRandomValue(0, 215), 255
    };

    // Sets color
    for (int i = 0; i < cells.size(); i++)
    {
        Cell& cell = cells[i];
        cell.color = new_color;
    }
    chosen_cell = &cells[GetRandomValue(0, cells.size()-1)];

    float L_changer = GetRandomValue(10, 40) / 1000.0f;

    colorm::Rgb chosen_rgb(chosen_cell->color.r, chosen_cell->color.g, chosen_cell->color.b); // Sets color to colorm rgb
    colorm::Oklab chosen_oklab(chosen_rgb); // Converts colorm rgb to oklab
    chosen_oklab.setLightness(chosen_oklab.lightness() + L_changer); // Sets the lightness of the colorm oklab
    
    colorm::Rgb chosen_oklab_rgb(chosen_oklab); // Converts the oklab back to colorm rgb    
    chosen_cell->color = Color
        { 
            (unsigned char)chosen_oklab_rgb.red(),
            (unsigned char)chosen_oklab_rgb.green(),
            (unsigned char)chosen_oklab_rgb.blue(), 255
        }; // Sets the chosen_cell color to the colorm rgb color
}

template <typename T>
T LoadData(const char *filepath)
{
    int dataSize = 0;

    void *loadedData = ReadFromAppStorage(filepath, &dataSize);

    if (loadedData == NULL || dataSize != sizeof(T))
    {
        if (loadedData != NULL)
            RL_FREE(loadedData);

        return T();
    }

    T data;
    memcpy(&data, loadedData, sizeof(T));

    RL_FREE(loadedData);

    return data;
}

int main(void)
{
    InitWindow(0, 0, "raylib [core] example - basic window");
    SetTargetFPS(60);

    const int WIDTH = GetScreenWidth();
    const int HEIGHT = GetScreenHeight();

    GuiSetStyle(DEFAULT, TEXT_SIZE, (5.0/100.0)*WIDTH);

    Texture2D cross_tex = LoadTexture("cross.png");
    cross_tex.width = (15/100.0) * WIDTH;
    cross_tex.height = (15/100.0) * WIDTH;
    Texture2D tick_tex = LoadTexture("tick.png");
    tick_tex.width = (15/100.0) * WIDTH;
    tick_tex.height = (15/100.0) * WIDTH;

    int points = 0;
    int high_score;
    bool dead = false;

    float CELL_SIZE = (15/100.0) * WIDTH;
    for (int i = 0; i < 3; i++) // width
    {
        for (int j = 0; j < 3; j++) // height
        {
            float cell_x = (WIDTH/2 + i*CELL_SIZE) - (3*CELL_SIZE/2);
            float cell_y = (HEIGHT/2 + j*CELL_SIZE) - (3*CELL_SIZE/2);

            cells.push_back(Cell {cell_x, cell_y});
        }
    }

    Cell* chosen_cell = &cells[GetRandomValue(0, cells.size()-1)];
    SetCellsNewColor(chosen_cell);

    while (!WindowShouldClose())
    {
        if (points > high_score)
        {
            WriteToAppStorage("highscore.data", &high_score, sizeof(high_score));
            high_score = LoadData<int>("highscore.data");
        }

        BeginDrawing();

        ClearBackground(DARKGRAY);

        int title_font_size = (5.0/100.0)*WIDTH;
        int title_length = MeasureText("Color Picker Game", title_font_size);
        DrawText("Color Picker Game", WIDTH/2-title_length/2, 150, title_font_size, WHITE);

        std::string points_str = "Points: " + std::to_string(points);
        int points_str_font_size = (5.0/100.0)*WIDTH;
        int points_str_length = MeasureText(points_str.c_str(), title_font_size);
        DrawText(points_str.c_str(), WIDTH/2-points_str_length/2, 250, points_str_font_size, WHITE);

        std::string highscore_str = "High Score: " + std::to_string(high_score);
        int highscore_str_font_size = (5.0/100.0)*WIDTH;
        int highscore_str_length = MeasureText(highscore_str.c_str(), title_font_size);
        DrawText(highscore_str.c_str(), WIDTH/2-highscore_str_length/2, 350, highscore_str_font_size, WHITE);

        auto It = std::find_if(cells.begin(), cells.end(),
            [chosen_cell](Cell& c)
            {
                return &c == chosen_cell;
            });

        if (It != cells.end())
        {
            int Index = It - cells.begin();

            std::string s = "chosen_cell_r: " + std::to_string(chosen_cell->color.r)
                + "\nother: " + std::to_string(cells[0].color.r)
                + ", i: " + std::to_string(Index);
                
            DrawText(s.c_str(), 200, 400, 50, WHITE);
        }

        Cell* cell_clicked_on;
        for (int i = 0; i < cells.size(); i++)
        {
            Cell& cell = cells[i];

            DrawRectangle(cell.x, cell.y, CELL_SIZE, CELL_SIZE, cell.color);
            // DrawCircle(chosen_cell->x, chosen_cell->y, 5, BLACK);

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(GetMousePosition(), Rectangle{cell.x, cell.y, CELL_SIZE, CELL_SIZE}) && !dead
            )
            {
                if (&cell == chosen_cell)
                {
                    // If you got it correct
                    points++;
                    SetCellsNewColor(chosen_cell);
                }
                else
                {
                    // If you got it wrong
                    dead = true;
                    cell_clicked_on = &cell;
                }
            }
        }

        if (dead)
        {
            DrawTexture(cross_tex, cell_clicked_on->x, cell_clicked_on->y, WHITE);
            DrawTexture(tick_tex, chosen_cell->x, chosen_cell->y, WHITE);

            if (GuiButton({(float)(WIDTH/2-((80.0/100.0)*WIDTH)/2), (float)HEIGHT-230, (float)(80.0/100.0)*WIDTH, 200}, "Play  Again!"))
            {
                points = 0;

                SetCellsNewColor(chosen_cell);

                dead = false;
            }
        }
        
        EndDrawing();
    }

    CloseWindow();

    return 0;
}