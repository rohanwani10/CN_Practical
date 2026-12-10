#include <graphics.h>
#include <conio.h>
#include <iostream.h>
#include <stdio.h>

#define XSTART 70
#define YPOS 220
#define HIGH 120
#define LOW 320
#define WIDTH 60
#define MAXBITS 9

#define COLOR_ZERO RED
#define COLOR_ONE GREEN

// Draw vertical transition
void transition(int x, int y1, int y2)
{
    if (y1 != y2)
        line(x, y1, x, y2);
}

// Return color according to bit
int bitColor(int bit)
{
    return (bit == 1) ? COLOR_ONE : COLOR_ZERO;
}

// Draw axis and bit boundaries
void drawAxis(int n)
{
    int i;
    char temp[10];

    cleardevice();
    setcolor(WHITE);

    line(40, HIGH - 40, 40, LOW + 20);
    line(40, YPOS, XSTART + n * WIDTH + 30, YPOS);

    outtextxy(10, HIGH, "+V");
    outtextxy(10, YPOS - 5, "0V");
    outtextxy(10, LOW, "-V");

    for (i = 0; i <= n; i++)
    {
        int x = XSTART + i * WIDTH;

        line(x, YPOS - 10, x, YPOS + 10);

        if (i < n)
        {
            sprintf(temp, "%d", i);
            outtextxy(x + WIDTH / 2 - 5, YPOS + 25, temp);
        }
    }

    for (i = 0; i < n; i++)
    {
        int x1 = XSTART + i * WIDTH;
        int x2 = x1 + WIDTH;

        line(x1, 350, x2, 350);
        line(x1, 345, x1, 355);
        line(x2, 345, x2, 355);
    }

    outtextxy(60, 370, "Tb (One Bit Time)");
}

// Display input bits
void showBits(int bits[], int n)
{
    int i;
    char temp[5];

    setcolor(WHITE);

    for (i = 0; i < n; i++)
    {
        temp[0] = bits[i] + '0';
        temp[1] = '\0';

        outtextxy(XSTART + i * WIDTH + WIDTH / 2 - 5,
                  70, temp);
    }
}

// 1. Polar NRZ
void drawPolarNRZ(int bits[], int n)
{
    int x, i, y, next;

    drawAxis(n);
    showBits(bits, n);

    x = XSTART;

    for (i = 0; i < n; i++)
    {
        y = (bits[i] == 1) ? HIGH : LOW;

        setcolor(bitColor(bits[i]));
        line(x, y, x + WIDTH, y);

        if (i < n - 1)
        {
            next = (bits[i + 1] == 1) ? HIGH : LOW;

            setcolor(bitColor(bits[i + 1]));
            transition(x + WIDTH, y, next);
        }

        x += WIDTH;
    }
}

// 2. Unipolar NRZ
void drawUnipolarNRZ(int bits[], int n)
{
    int x, i, y, next;

    drawAxis(n);
    showBits(bits, n);

    x = XSTART;

    for (i = 0; i < n; i++)
    {
        y = (bits[i] == 1) ? HIGH : YPOS;

        setcolor(bitColor(bits[i]));
        line(x, y, x + WIDTH, y);

        if (i < n - 1)
        {
            next = (bits[i + 1] == 1) ? HIGH : YPOS;

            setcolor(bitColor(bits[i + 1]));
            transition(x + WIDTH, y, next);
        }

        x += WIDTH;
    }
}

// 3. NRZ Inverted (NRZ-I)
void drawNRZI(int bits[], int n)
{
    int x, i;
    int lastLevel = LOW;
    int currentLevel;

    drawAxis(n);
    showBits(bits, n);

    x = XSTART;

    for (i = 0; i < n; i++)
    {
        if (bits[i] == 1)
            currentLevel = (lastLevel == HIGH) ? LOW : HIGH;
        else
            currentLevel = lastLevel;

        setcolor(bitColor(bits[i]));

        transition(x, lastLevel, currentLevel);
        line(x, currentLevel, x + WIDTH, currentLevel);

        lastLevel = currentLevel;
        x += WIDTH;
    }
}

// 4. Bipolar NRZ (AMI)
void drawBipolarNRZ(int bits[], int n)
{
    int x, i, y;
    int polarity = 1;

    drawAxis(n);
    showBits(bits, n);

    x = XSTART;

    for (i = 0; i < n; i++)
    {
        if (bits[i] == 1)
        {
            if (polarity == 1)
            {
                y = HIGH;
                polarity = -1;
            }
            else
            {
                y = LOW;
                polarity = 1;
            }
        }
        else
        {
            y = YPOS;
        }

        setcolor(bitColor(bits[i]));
        line(x, y, x + WIDTH, y);

        if (i < n - 1)
        {
            int next;
            int tempPolarity = polarity;

            if (bits[i + 1] == 1)
                next = (tempPolarity == 1) ? HIGH : LOW;
            else
                next = YPOS;

            setcolor(bitColor(bits[i + 1]));
            transition(x + WIDTH, y, next);
        }

        x += WIDTH;
    }
}

// 5. Manchester Encoding
void drawManchester(int bits[], int n)
{
    int x, i, first, second, nextFirst;

    drawAxis(n);
    showBits(bits, n);

    x = XSTART;

    for (i = 0; i < n; i++)
    {
        if (bits[i] == 1)
        {
            first = LOW;
            second = HIGH;
        }
        else
        {
            first = HIGH;
            second = LOW;
        }

        setcolor(bitColor(bits[i]));

        line(x, first, x + WIDTH / 2, first);
        transition(x + WIDTH / 2, first, second);
        line(x + WIDTH / 2, second, x + WIDTH, second);

        if (i < n - 1)
        {
            nextFirst = (bits[i + 1] == 1) ? LOW : HIGH;

            setcolor(bitColor(bits[i + 1]));
            transition(x + WIDTH, second, nextFirst);
        }

        x += WIDTH;
    }
}

// 6. Differential Manchester Encoding
void drawDiffManchester(int bits[], int n)
{
    int x, i, startLevel, endLevel;
    int lastLevel = LOW;

    drawAxis(n);
    showBits(bits, n);

    x = XSTART;

    for (i = 0; i < n; i++)
    {
        if (bits[i] == 0)
            startLevel = (lastLevel == HIGH) ? LOW : HIGH;
        else
            startLevel = lastLevel;

        endLevel = (startLevel == HIGH) ? LOW : HIGH;

        setcolor(bitColor(bits[i]));

        transition(x, lastLevel, startLevel);

        line(x, startLevel, x + WIDTH / 2, startLevel);
        transition(x + WIDTH / 2, startLevel, endLevel);
        line(x + WIDTH / 2, endLevel, x + WIDTH, endLevel);

        lastLevel = endLevel;
        x += WIDTH;
    }
}

int main()
{
    int gd = DETECT;
    int gm;

    int bits[MAXBITS];
    int n, i, choice;

    initgraph(&gd, &gm, "C:\\TURBOC3\\BGI");

    if (graphresult() != grOk)
    {
        cout << "Graphics initialization error!";
        getch();
        return 0;
    }

    cout << "Enter number of bits: ";
    cin >> n;

    if (n <= 0 || n > MAXBITS)
    {
        cout << "Maximum " << MAXBITS << " bits allowed!";
        getch();
        closegraph();
        return 0;
    }

    cout << "Enter bits (0/1): ";

    for (i = 0; i < n; i++)
    {
        cin >> bits[i];

        if (bits[i] != 0 && bits[i] != 1)
        {
            cout << "Invalid binary input!";
            getch();
            closegraph();
            return 0;
        }
    }

    do
    {
        clrscr();

        cout << "\n======= LINE CODING MENU =======\n";

        cout << "1. Polar NRZ\n";
        cout << "2. Unipolar NRZ\n";
        cout << "3. NRZ Inverted\n";
        cout << "4. Bipolar NRZ (AMI)\n";
        cout << "5. Manchester\n";
        cout << "6. Differential Manchester\n";
        cout << "7. Exit\n";

        cout << "\nEnter choice: ";
        cin >> choice;

        switch (choice)
        {
        case 1:
            drawPolarNRZ(bits, n);
            break;

        case 2:
            drawUnipolarNRZ(bits, n);
            break;

        case 3:
            drawNRZI(bits, n);
            break;

        case 4:
            drawBipolarNRZ(bits, n);
            break;

        case 5:
            drawManchester(bits, n);
            break;

        case 6:
            drawDiffManchester(bits, n);
            break;

        case 7:
            break;

        default:
            cout << "Invalid choice!";
            getch();
        }

        if (choice >= 1 && choice <= 6)
        {
            setcolor(WHITE);
            outtextxy(100, 420, "Press any key to continue...");
            getch();
        }

    } while (choice != 7);

    closegraph();

    return 0;
}
