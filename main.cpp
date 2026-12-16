#include "bdd.h"

#include <iostream>

using namespace std;

const int ROWS = 3;
const int COLS = 3;
const int N = ROWS * COLS;
const int M = 4;

constexpr int bits_for(int n) {
    int b = 0;
    while ((1 << b) < n) b++;
    return b;
}
constexpr int LOG_N = bits_for(N);
constexpr int VAR_NUM = N * M * LOG_N;

const char* VALUE[M][N] = {
    {"Алиса", "Борис", "Вика", "Гоша", "Даша", "Егор", "Женя", "Зоя", "Илья"},
    {"фронтенд", "бэкенд", "DevOps", "QA", "мобильная разработка", "ML", "геймдев", "кибербезопасность", "аналитика данных"},
    {"JavaScript", "Go", "Python", "C++", "Rust", "Haskell", "Java", "Kotlin", "TypeScript"},
    {"VS Code", "Vim", "Emacs", "IntelliJ", "Sublime", "Visual Studio", "Neovim", "Eclipse", "Zed"},
};

enum { NAME = 0, SPEC = 1, LANG = 2, TOOL = 3 };

enum { LEFT = 0, DOWN_RIGHT = 1 };
const int DIRS = 2;
const int DIR_DR[DIRS] = {0, 1};
const int DIR_DC[DIRS] = {-1, 1};

struct Type1 { int i, k, j; };
const Type1 T1[] = {
    {4, NAME, 8},    // на месте 4 сидит Илья
    {2, SPEC, 0},    // на месте 2 сидит фронтендер
    {6, LANG, 2},    // на месте 6 пишут на Python
    {8, TOOL, 8},    // на месте 8 работают в Zed
    {0, NAME, 4},    // на месте 0 сидит Даша
    {7, SPEC, 7},    // на месте 7 сидит специалист по кибербезопасности
    {3, LANG, 0},    // на месте 3 пишут на JavaScript
};

struct Type2 { int k1, j1, k2, j2; };
const Type2 T2[] = {
    {NAME, 0, SPEC, 5},   // Алиса - ML-инженер
    {NAME, 1, LANG, 8},   // Борис пишет на TypeScript
    {NAME, 3, TOOL, 1},   // Гоша работает в Vim
    {SPEC, 4, LANG, 7},   // мобильный разработчик пишет на Kotlin
    {SPEC, 6, TOOL, 5},   // геймдевелопер работает в Visual Studio
};

struct Type3 { int dir, k1, j1, k2, j2; };
const Type3 T3[] = {
    {LEFT, NAME, 7, SPEC, 5},         // слева от Зои сидит ML-инженер
    {LEFT, NAME, 5, LANG, 4},         // слева от Егора пишут на Rust
    {DOWN_RIGHT, SPEC, 2, TOOL, 0},   // справа-снизу от DevOps-инженера работают в VS Code
    {DOWN_RIGHT, TOOL, 3, NAME, 3},   // справа-снизу от пользователя IntelliJ сидит Гоша
    {LEFT, TOOL, 5, NAME, 8},         // слева от пользователя Visual Studio сидит Илья
};

struct Type4 { int k1, j1, k2, j2; };
const Type4 T4[] = {
    {LANG, 8, SPEC, 3},   // рядом с тем, кто пишет на TypeScript, сидит QA-инженер
    {LANG, 6, NAME, 0},   // рядом с тем, кто пишет на Java, сидит Алиса
    {LANG, 3, TOOL, 7},   // рядом с тем, кто пишет на C++, работают в Eclipse
    {SPEC, 8, NAME, 3},   // рядом с аналитиком данных сидит Гоша
};

template <class T, int K> int count_of(const T (&)[K]) { return K; }

bdd p[M][N][N];

int var_index(int i, int k, int t) {
    return i * M * LOG_N + k * LOG_N + t;
}

void build_p() {
    for (int k = 0; k < M; k++)
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++) {
                p[k][i][j] = bddtrue;
                for (int t = 0; t < LOG_N; t++) {
                    int v = var_index(i, k, t);
                    p[k][i][j] &= ((j >> t) & 1) ? bdd_ithvar(v) : bdd_nithvar(v);
                }
            }
}

int neighbor(int i, int dir, bool glue) {
    int r = i / COLS + DIR_DR[dir];
    int c = i % COLS + DIR_DC[dir];

    if (r < 0 || r >= ROWS) return -1;

    if (glue)
        c = (c + COLS) % COLS;
    else if (c < 0 || c >= COLS)
        return -1;

    return r * COLS + c;
}

bdd type1(const Type1& c) {
    return p[c.k][c.i][c.j];
}

bdd type2(const Type2& c) {
    bdd f = bddtrue;
    for (int i = 0; i < N; i++)
        f &= bdd_biimp(p[c.k1][i][c.j1], p[c.k2][i][c.j2]);
    return f;
}

bdd neighbor_rule(int dir, int k1, int j1, int k2, int j2, bool glue) {
    bdd f = bddtrue;
    for (int i = 0; i < N; i++) {
        int n = neighbor(i, dir, glue);
        if (n >= 0)
            f &= bdd_imp(p[k1][i][j1], p[k2][n][j2]);
        else
            f &= !p[k1][i][j1];
    }
    return f;
}

bdd type3(const Type3& c, bool glue) {
    return neighbor_rule(c.dir, c.k1, c.j1, c.k2, c.j2, glue);
}

bdd type4(const Type4& c, bool glue) {
    bdd f = bddfalse;
    for (int d = 0; d < DIRS; d++)
        f |= neighbor_rule(d, c.k1, c.j1, c.k2, c.j2, glue);
    return f;
}

void add_type5(bdd& F) {
    for (int k = 0; k < M; k++)
        for (int i1 = 0; i1 < N; i1++)
            for (int i2 = i1 + 1; i2 < N; i2++)
                for (int j = 0; j < N; j++)
                    F &= bdd_imp(p[k][i1][j], !p[k][i2][j]);
}

void add_type6(bdd& F) {
    for (int i = 0; i < N; i++)
        for (int k = 0; k < M; k++) {
            bdd any = bddfalse;
            for (int j = 0; j < N; j++) any |= p[k][i][j];
            F &= any;
        }
}

bdd solve(bool glue) {
    bdd F = bddtrue;
    for (int n = 0; n < count_of(T1); n++) F &= type1(T1[n]);
    for (int n = 0; n < count_of(T2); n++) F &= type2(T2[n]);
    for (int n = 0; n < count_of(T3); n++) F &= type3(T3[n], glue);
    for (int n = 0; n < count_of(T4); n++) F &= type4(T4[n], glue);
    add_type6(F);
    add_type5(F);
    return F;
}

bdd extra(bool glue) {
    return type1(Type1{0, LANG, 1}) // на месте 0 пишут на Go
         & type4(Type4{LANG, 5, TOOL, 3}, glue) // рядом с Haskell работают в IntelliJ
         & type3(Type3{LEFT, SPEC, 3, LANG, 0}, glue); // слева от QA пишут на JavaScript
}

int decode(char* varset, int i, int k) {
    int value = 0;
    for (int t = 0; t < LOG_N; t++)
        value |= varset[var_index(i, k, t)] << t;
    return value;
}

void print_solution(char* varset, int size) {
    for (int i = 0; i < N; i++) {
        cout << i << ":";
        for (int k = 0; k < M; k++) cout << (k ? ", " : " ") << VALUE[k][decode(varset, i, k)];
        cout << "\n";
    }
    cout << "\n";
}

int main() {
    bdd_init(1000000, 100000);
    bdd_setvarnum(VAR_NUM);
    bdd_gbc_hook(NULL);
    build_p();

    for (int glue = 0; glue < 2; glue++) {
        bdd base = solve(glue);
        bdd F = base & extra(glue);
        cout << (glue ? "Со склейкой" : "Без склейки") << "\n";
        cout << "Решений по 21 обязательному условию: " << bdd_satcount(base) << "\n";
        cout << "Решений с доп. условиями: " << bdd_satcount(F) << "\n\n";
        bdd_allsat(F, print_solution);
    }

    bdd_done();
    return 0;
}
