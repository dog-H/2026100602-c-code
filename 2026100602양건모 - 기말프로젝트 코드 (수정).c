
// 헤더파일
#include <stdio.h> // 표준 입출력
#include <conio.h> // 입력 확인, 읽기
#include <windows.h> // 윈도우즈 제공 기능 사용
#include <stdlib.h> // 다양한 기능(난수생성, 프로그램제어 등) 사용
#include <string.h> // 문자열 관련 기능 사용


// 게임 요소 수정하기
#define Width 100 // (시스템) - 화면 가로 크기
#define Length 40 // (시스템) - 화면 세로 크기
#define life 3 // (인게임) - 목숨 개수
#define MAX_WORDS  10 // (인게임) - 최대 단어 개수

struct FallingWord {
    int wordIndex; // 단어리스트에서 인덱스
    int x; // 가로 위치
    int y; // 세로 위치
    int active; // 활성화 여부 (1,0)
};


// 함수 선언
int input(void);
int MoveCursor(short x, short y);
int RandomNum(int num);
int StartScreen(void);
void RunGame(void); // (수정 사항)
void PrintWidthLine(void);
void CleanWidth(int y);
void FallWord(struct FallingWord fallingWords[], const char* WordList[], int* lives, int* fallTicks, int stdY, int inputY, int* cursorMoved); // 단어낙하 (추가)
void ActivateWord(struct FallingWord fallingWords[], const char* WordList[], int listSize, int* spawnTicks, int* cursorMoved); // 단어생성 (추가)




/*=======================================================================*/
/*                               메인 함수                               */
/*=======================================================================*/
int main(void) {

    SetConsoleOutputCP(CP_UTF8); // 한글 깨짐 방지

    switch (StartScreen()) {
    case 1: // 시작화면에서 시작(1) 눌렀으므로 게임 시작
        RunGame();
        break;
    case 0: // 시작화면에서 종료(0) 눌렀으므로 코드 종료
        break;
    }

    return 0;
}




/*=======================================================================*/
/*                             입력 반환 함수                            */
/*=======================================================================*/
int input(void) {

    if (_kbhit() != 0) {
        return(_getch());
    } // 입력이 있으면 그 문자의 아스키코드(정수) 반환

    return -1;
}




/*=======================================================================*/
/*                          무작위 숫자 설정 함수                        */
/*=======================================================================*/
int RandomNum(int num) {
    return rand() % (num + 1);
} // num 이하 숫자 중 하나를 무작위로 반환




/*=======================================================================*/
/*                           입력 위치 변경 함수                         */
/*=======================================================================*/
int MoveCursor(short x, short y) {

    COORD position = { x,y };

    return SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), position);
} // 이동 성공 시 아무 숫자 반환, 실패하면 0반환




/*=======================================================================*/
/*                         시작화면 설정 함수                            */
/*=======================================================================*/
int StartScreen(void) {

    int line = Length / 2 - 1;

    if (Width < 70 || Length < 20 || Width > 200 || Length > 50) {
        printf("코드에서 넓이 혹은 길이를 기준보다 높게 수정하고 다시 실행하십시오.");
        exit(0);
    }
    printf("화면을 전체화면으로 설정한 뒤 스페이스바를 눌러주십시오.\n");

    while (1) {
        int inputkey = input();

        if (inputkey == 32) {
            if (MoveCursor(Width, Length - 1) != 0) {
                break;
            } // 이동을 성공했다면 해당 반복 빠져나감

            CleanWidth(0);
            MoveCursor(0, 0);
            printf("창을 전체화면으로 설정하십시오.\n");
        }

        Sleep(10);  // 무한 반복 과부화 방지
    }

    MoveCursor(0, 0);
    PrintWidthLine();
    MoveCursor(0, line);
    printf("                            ");
    printf("게임을 시작하려면 스페이스바를 누르시오.\n");
    printf("                                ");
    printf("게임을 종료하려면 ESC를 누르시오.");
    MoveCursor(0, Length - 6);
    PrintWidthLine();
    MoveCursor(0, Length - 1);
    PrintWidthLine();

    while (1) {
        int inputnum = input();

        if (inputnum == 32) {
            CleanWidth(line);
            CleanWidth(line + 1);
            return 1;
        } // 스페이스(32)가 입력됐으면 게임 시작 (1반환)

        else if (inputnum == 27) {
            CleanWidth(line);
            CleanWidth(line + 1);
            MoveCursor(0, line);
            printf("                                        ");
            printf("게임 종료");
            MoveCursor(0, Length);
            return 0;
        } // ESC(27)가 입력됐으면 게임 종료 (0반환)

        Sleep(10); // 무한 반복 과부하 방지
    }
}




/*=======================================================================*/
/*                              인게임 실행                              */
/*=======================================================================*/
void RunGame(void) {
    const char* WordList[] = {
        "apple", "acid", "rain", "python",
        "artificial", "intelligence", "hello",
        "world", "word", "list", "pointer",
        "score", "life", "return", "game"
    };
    int listSize = (int)(sizeof(WordList) / sizeof(WordList[0]));

    struct FallingWord fallingWords[MAX_WORDS] = {0}; // 구조체를 담은 배열. 낙하하는 단어들이 들어가며, 초기화로 구조체의 모든 요소가 0이됨.

    int lives = life;
    int score = 0;
    int stdY = Length - 6; // 기준선 좌표

    int fallTicks = 0;
    int spawnTicks = 200;

    char inputwordlist[32] = ""; // 입력 배열을 32칸 확보
    int typedLength = 0;
    int inputX = Width / 2;
    int inputY = Length - 5;
    int inputLimit = (int)sizeof(inputwordlist) - 1; // 맨끝 널문자를 위해 1칸을 빼면 31자까지 입력가능

    if (inputLimit > Width - inputX) {
        inputLimit = Width - inputX;
    }


    MoveCursor(0, inputY);
    printf("목숨 : %d", lives);

    MoveCursor(0, inputY + 1);
    printf("점수 : %d", score);


    while (lives > 0) {
        int key = input();
        int redrawInput = 0;  // 입력 내용 수정 확인
        int cursorMoved = 0;  // 입력창 외 커서 이동 확인

        if (key >= 'a' && key <= 'z' && typedLength < inputLimit) {
            inputwordlist[typedLength] = (char)key;
            typedLength++;
            inputwordlist[typedLength] = '\0';
            redrawInput = 1;
        } // 알파벳이 눌렸다면 입력배열에 추가

        else if (key == '\b' && typedLength > 0) {
            typedLength--;
            inputwordlist[typedLength] = '\0';
            redrawInput = 1;
        } // 백스페이스(\b)가 눌렸다면 마지막 문자를 널문자로 설정 (배열에서 제거)

        else if ((key == '\r' || key == ' ') && typedLength > 0) {
            int match = -1;

            for (int i = 0; i < MAX_WORDS; i++) {

                if (fallingWords[i].active &&
                    strcmp(inputwordlist, WordList[fallingWords[i].wordIndex]) == 0) {

                    if (match == -1 ||
                        fallingWords[i].y > fallingWords[match].y) {
                        match = i;
                    }
                }
            }

            if (match != -1) { // 인덱스가 있다면 (입력한 문자열이 낙하하는 단어 배열중에 있다면)
                int wordLength = strlen(WordList[fallingWords[match].wordIndex]); // 단어 길이 확인
                MoveCursor(fallingWords[match].x, fallingWords[match].y);
                printf("%*s", wordLength, ""); // 그 길이만큼 칸수 확보, 출력값이 없으므로 결과적으로 '단어길이만큼 공백을 출력'
                fallingWords[match].active = 0;

                score += 10;
                MoveCursor(0, inputY + 1);
                printf("점수 : %d", score);
            }

            typedLength = 0;
            inputwordlist[0] = '\0';
            redrawInput = 1;
        } // 엔터(\r)나 스페이스바( )가 눌렸으면 입력한 문자열로 일치확인, 일치하면 점수획득, 입력했던 배열/길이 초기화

        FallWord(fallingWords, WordList, &lives, &fallTicks, stdY, inputY, &cursorMoved); // 단어 낙하하기 (수정사항)

        if (lives == 0) {
            break;
        }

        ActivateWord(fallingWords, WordList, listSize, &spawnTicks, &cursorMoved); // 단어 생성하기 (수정사항)

        // 입력 내용이 바뀌었다면 입력된 요소를 입력창에 다시 출력
        if (redrawInput) {
            MoveCursor(inputX, inputY);
            printf("%-*s", inputLimit, inputwordlist);
        }

        // 커서를 다시 입력창 맨끝에 위치시키기
        if (redrawInput || cursorMoved) {
            MoveCursor(inputX + typedLength, inputY);
        }

        Sleep(10);
        fallTicks++;
        spawnTicks++;
    }

    MoveCursor(Width / 2 - 7, Length / 2 - 4);
    printf("게임 종료!");
    MoveCursor(Width / 2 - 7, Length / 2 - 3);
    printf("점수 : %d", score);
    MoveCursor(0, Length);
}




/*=======================================================================*/
/*                            단어 낙하 함수                             */
/*=======================================================================*/
void FallWord(struct FallingWord fallingWords[], const char* WordList[], int* lives, int* fallTicks, int stdY, int inputY, int* cursorMoved) {

    if (*fallTicks >= 50) {
        *fallTicks = 0;

        // 낙하하기 전 위치의 단어 지우기
        for (int i = 0; i < MAX_WORDS; i++) {

            if (fallingWords[i].active) {
                int wordLength = strlen(WordList[fallingWords[i].wordIndex]);

                MoveCursor(fallingWords[i].x, fallingWords[i].y);
                printf("%*s", wordLength, "");

                *cursorMoved = 1; // 단어를 지우며 이동된 커서가 입력창 벗어남
            }
        }

        for (int i = 0; i < MAX_WORDS; i++) {
            if (fallingWords[i].active) { // 활성화 상태인 단어는
                fallingWords[i].y++; // y좌표 증가 (낙하)

                if (fallingWords[i].y >= stdY) { // 만약 기준선과 좌표가 같다면
                    fallingWords[i].active = 0;
                    (*lives)--; // 비활성화 후 목숨차감
                    MoveCursor(0, inputY);
                    printf("목숨 : %d", *lives);

                    if (*lives == 0) {
                        break;
                    }
                }
            }
        }

        if (*lives == 0) {
            return;
        } // 목숨이 0이면 아래 코드(이동된 단어 출력) 필요 없이 함수 종료

        for (int i = 0; i < MAX_WORDS; i++) {
            if (fallingWords[i].active) { // 남아 있는(활성화 상태) 단어는
                MoveCursor(fallingWords[i].x, fallingWords[i].y);
                printf("%s", WordList[fallingWords[i].wordIndex]); // 새로운 위치에 출력하기
            }
        }
    }
}




/*=======================================================================*/
/*                            단어 생성 함수                             */
/*=======================================================================*/
void ActivateWord(struct FallingWord fallingWords[], const char* WordList[], int listSize, int* spawnTicks, int* cursorMoved) {

    if (*spawnTicks >= 100) {
        *spawnTicks = 0;

        // 비활성화 된 단어를 새로운 단어로 교체하고 활성화
        for (int i = 0; i < MAX_WORDS; i++) {

            if (fallingWords[i].active == 0) {

                int index = RandomNum(listSize - 1);
                int wordLength = (int)strlen(WordList[index]);

                fallingWords[i].wordIndex = index;
                fallingWords[i].x = RandomNum(Width - wordLength);
                fallingWords[i].y = 1;
                fallingWords[i].active = 1;

                MoveCursor(fallingWords[i].x, fallingWords[i].y);
                printf("%s", WordList[index]);

                *cursorMoved = 1; // 단어를 새로운 위치에 출력하며 입력창 벗어남
                break;
            }
        }
    }
}




/*=======================================================================*/
/*                         가로 줄 출력 (=======)                        */
/*=======================================================================*/
void PrintWidthLine(void) {

    for (int i = 0; i < Width; i++) {
        printf("=");
    }
} // = 를 화면길이만큼 출력해 가로줄 생성




/*=======================================================================*/
/*                       가로 줄 초기화 (       )                        */
/*=======================================================================*/
void CleanWidth(int y) {
    MoveCursor(0, y);
    for (int i = 0; i < Width; i++) {
        printf(" ");
    }
} // y좌표에서 공백을 화면길이만큼 출력해 문자 삭제