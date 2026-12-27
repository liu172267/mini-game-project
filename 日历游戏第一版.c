#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <conio.h>
#include <windows.h>

/* ================= 常量 ================= */
#define COLOR_NORMAL    7     /* 普通文字：白/灰 */
#define COLOR_WRONG     12    /* 猜错标记：红 */
#define COLOR_CORRECT   10    /* 猜对标记：绿 */
#define CELL_FORMAT     "%3d "  /* 日期单元格打印格式（3 位数字 + 空格） */
#define EMPTY_CELL      "    "  /* 空白单元格（4 个空格） */
#define MONTHS_PER_ROW  3     /* 全年视图每行显示几个月 */
#define MAX_GUESSES     10    /* 每轮最多猜 10 次 */

/* ================= 日期结构 ================= */
typedef struct {
    int year, month, day;
} Date;

/* ================= 基础工具 ================= */
void setColor(int c)
{
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), c);
}

void clearScreen(void)
{
    system("cls");
}

int isLeap(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

int getDays(int y, int m)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && isLeap(y)) return 29;
    return days[m - 1];
}

/* 返回 0 = 周一 ... 6 = 周日 */
int getWeekday(int y, int m, int d)
{
    if (m == 1 || m == 2) { m += 12; y--; }
    int w = (d + 2 * m + 3 * (m + 1) / 5 + y + y / 4 - y / 100 + y / 400 + 1) % 7;
    return (w + 6) % 7;
}

int sameDate(Date a, Date b)
{
    return a.year == b.year && a.month == b.month && a.day == b.day;
}

/* 返回 1 表示 a > b，-1 表示 a < b，0 表示相等 */
int compareDates(Date a, Date b)
{
    if (a.year  != b.year)  return a.year  > b.year  ? 1 : -1;
    if (a.month != b.month) return a.month > b.month ? 1 : -1;
    if (a.day   != b.day)   return a.day   > b.day   ? 1 : -1;
    return 0;
}

/* ================= 随机日期 ================= */
Date randomDate(void)
{
    Date d;
    d.year  = 1900 + rand() % 200;               /* 1900 ~ 2099 */
    d.month = 1 + rand() % 12;
    d.day   = 1 + rand() % getDays(d.year, d.month);
    return d;
}

/* ================= 渲染：单元格颜色判定 ================= */
/*
 * 判定某个日期单元格的颜色：
 *   1. 若该日期在历史猜测中：猜对→绿，猜错→红
 *   2. 若 showAnswer 为真且该日期是目标日期：绿
 *   3. 否则白色
 */
int getCellColor(int y, int m, int d,
                 Date *guesses, int n, Date target, int showAnswer)
{
    for (int i = 0; i < n; i++)
    {
        if (guesses[i].year == y && guesses[i].month == m && guesses[i].day == d)
        {
            if (sameDate(guesses[i], target)) return COLOR_CORRECT;
            return COLOR_WRONG;
        }
    }
    if (showAnswer && y == target.year && m == target.month && d == target.day)
    {
        return COLOR_CORRECT;
    }
    return COLOR_NORMAL;
}

void printDayCell(int y, int m, int d,
                  Date *guesses, int n, Date target, int showAnswer)
{
    setColor(getCellColor(y, m, d, guesses, n, target, showAnswer));
    printf(CELL_FORMAT, d);
}

/* ================= 渲染：全年视图 ================= */
void printYearView(int year, Date *guesses, int n, Date target, int showAnswer)
{
    for (int startMonth = 1; startMonth <= 12; startMonth += MONTHS_PER_ROW)
    {
        /* 月份标题行 */
        for (int i = 0; i < MONTHS_PER_ROW; i++)
        {
            int m = startMonth + i;
            if (m > 12) break;
            printf("      %d年%2d月            ", year, m);
        }
        printf("\n");

        /* 星期行（全部白色） */
        for (int i = 0; i < MONTHS_PER_ROW; i++)
        {
            int m = startMonth + i;
            if (m > 12) break;
            setColor(COLOR_NORMAL);
            printf("  一  二  三  四  五 ");
            printf(" 六  日 ");
            printf(" ");
        }
        printf("\n");

        /* 日期行（最多 6 行） */
        for (int line = 0; line < 6; line++)
        {
            for (int i = 0; i < MONTHS_PER_ROW; i++)
            {
                int m = startMonth + i;
                if (m > 12) break;

                int first = getWeekday(year, m, 1);
                int total = getDays(year, m);

                for (int col = 0; col < 7; col++)
                {
                    int d = line * 7 + col - first + 1;
                    if (d >= 1 && d <= total)
                    {
                        printDayCell(year, m, d, guesses, n, target, showAnswer);
                    }
                    else
                    {
                        setColor(COLOR_NORMAL);
                        printf(EMPTY_CELL);
                    }
                }
                printf("  ");
            }
            printf("\n");
        }
        printf("\n");
    }
    setColor(COLOR_NORMAL);
}

/* ================= 渲染：历史记录 ================= */
void printGuesses(Date *guesses, int n, Date target)
{
    if (n == 0)
    {
        printf("\n（暂无猜测记录）\n");
        return;
    }
    printf("\n========== 历史记录 ==========\n");
    for (int i = 0; i < n; i++)
    {
        printf("第%2d次：%04d %02d %02d",
               i + 1, guesses[i].year, guesses[i].month, guesses[i].day);
        if (sameDate(guesses[i], target))
        {
            setColor(COLOR_CORRECT);
            printf("  √ 正确");
        }
        else
        {
            setColor(COLOR_WRONG);
            int cmp = compareDates(guesses[i], target);
            printf("  %s", cmp > 0 ? "太大了" : "太小了");
        }
        setColor(COLOR_NORMAL);
        printf("\n");
    }
    printf("==============================\n");
}

/* ================= 入口 ================= */
int main(void)
{
    srand((unsigned)time(NULL));

    printf("这是一个游戏程序，系统会随机生成一个日期，你可以猜猜它是什么。你共有10次机会，越快找到，分数越高哦。\n");
    printf("按任意键开始游戏...");
    getch();

    int totalScore  = 0;   /* 累计得分 */
    int totalRounds = 0;   /* 累计轮数 */

    while (1)
    {
        Date target = randomDate();          /* 隐藏的目标日期 */
        Date guesses[MAX_GUESSES];           /* 本轮所有猜测记录 */
        int  guessCount = 0;
        int  found = 0;

        /* ---------- 猜测循环 ---------- */
        while (guessCount < MAX_GUESSES)
        {
            clearScreen();
            printf("已用机会：%d / %d    累计得分：%d    累计轮数：%d\n\n",
                   guessCount, MAX_GUESSES, totalScore, totalRounds);

            printYearView(target.year, guesses, guessCount, target, 0);
            printGuesses(guesses, guessCount, target);

                        printf("\n请输入日期（格式：月 日，例如 5 20），按 q 退出：");

            char input[128];
            if (fgets(input, sizeof(input), stdin) == NULL)
            {
                continue;
            }
            input[strcspn(input, "\n")] = '\0';

            /* 退出 */
            if (input[0] == 'q' || input[0] == 'Q')
            {
                return 0;
            }

            /* 解析输入：只输入月和日，年份固定为目标年份 */
            Date g;
            g.year = target.year;          /* ← 唯一新增的一行 */
            if (sscanf(input, "%d %d", &g.month, &g.day) != 2)
            {
                printf("\n输入格式错误，请重新输入。按任意键继续...");
                getch();
                continue;
            }

            /* 验证日期合法性 */
            if (g.year < 1 || g.year > 9999 ||
                g.month < 1 || g.month > 12 ||
                g.day < 1 || g.day > getDays(g.year, g.month))
            {
                printf("\n无效的日期，请重新输入。按任意键继续...");
                getch();
                continue;
            }

            /* 记录本次猜测 */
            guesses[guessCount++] = g;

            /* 判定 */
            if (sameDate(g, target))
            {
                found = 1;
                break;
            }

            /* 猜错：提示大了还是小了 */
            int cmp = compareDates(g, target);
            setColor(COLOR_WRONG);
            printf("\n%s！", cmp > 0 ? "太大了" : "太小了");
            setColor(COLOR_NORMAL);
            printf("按任意键继续...");
            getch();
        }

        /* ---------- 本轮结束：显示答案 ---------- */
        clearScreen();
        printf("========== 本轮结束 ==========\n\n");
        printYearView(target.year, guesses, guessCount, target, 1);
        printGuesses(guesses, guessCount, target);

        if (found)
        {
            int roundScore = 10 * (MAX_GUESSES - guessCount);
            totalScore += roundScore;
            totalRounds++;
            printf("\n恭喜猜对了，本轮得分%d，累计得分%d，累计轮数%d，是否开启下一轮？(y/n)",
                   roundScore, totalScore, totalRounds);
        }
        else
        {
            printf("\n正确日期是%04d %02d %02d，是否开启下一轮游戏？(y/n)",
                   target.year, target.month, target.day);
        }

        /* 等待 y/n */
        while (1)
        {
            int c = getch();
            if (c == 'y' || c == 'Y') break;
            if (c == 'n' || c == 'N') return 0;
        }
    }

    return 0;
}