#include <stdio.h>
#include <string.h>
#include <time.h>

#define MAX_TASKS 5  // 최대 등록 개수
#define DATA_FILE "todo_progress.dat" // 전체 진행률을 포함한 저장 파일

// 할 일 하나의 정보 모음 구조체
struct Task {
    char title[100];     // 제목
    char deadline[30];   // 마감 문자열
    char steps[3][100];  // 세부 단계 3개 (=step)
    int complete[3];     // 각 Step의 진행률 (0~100%)
    int overallProgress; // Step이 모두 비어 있을 때 사용하는 전체 진행률
    time_t due;          // 날짜 비교용 시간 값
};

// 한 줄 입력받기 함수
// text: 입력 저장 배열, size: 배열 크기
// allowEmpty: 1이면 빈 Enter 허용, 0이면 재입력
int readLine(char text[], int size, int allowEmpty)
{
    while (1) {
        if (fgets(text, size, stdin) == NULL) {
            printf("(ERROR) Could not read input.\n");
            return 0;
        }

        char *newline = strchr(text, '\n'); // 줄바꿈 위치

        if (newline != NULL) {
            *newline = '\0';
        } else {
            int ch = getchar(); // 저장 공간 다음의 입력 문자

            if (ch != '\n' && ch != EOF) {
                // 저장 공간을 초과한 입력 비우기
                while ((ch = getchar()) != '\n' && ch != EOF) {
                }

                printf(
                    "(ERROR) Input too long. Enter again "
                    "(maximum %d bytes; English up to %d characters): ",
                    size - 1, size - 1
                );
                continue;
            }
        }

        if (!allowEmpty && text[0] == '\0') {
            printf("(ERROR) This field cannot be empty. Enter again: ");
            continue;
        }

        return 1;
    }
}

// 예아니오 질문 함수
// question: 화면에 표시할 질문
// 긍정은 1, 부정은 0, 입력 실패는 -1 반환
int askYesNo(const char question[])
{
    char answer[20]; // 사용자 응답

    while (1) {
        printf("%s (YES or NO): ", question);

        if (!readLine(answer, sizeof(answer), 0)) {
            return -1;
        }

        if (strcmp(answer, "Yes") == 0 ||
            strcmp(answer, "YES") == 0 ||
            strcmp(answer, "yes") == 0 ||
            strcmp(answer, "Y") == 0 ||
            strcmp(answer, "y") == 0) {
            return 1;
        }

        if (strcmp(answer, "No") == 0 ||
            strcmp(answer, "NO") == 0 ||
            strcmp(answer, "no") == 0 ||
            strcmp(answer, "N") == 0 ||
            strcmp(answer, "n") == 0) {
            return 0;
        }

        printf("(ERROR) Please enter YES or NO.\n");
    }
}

// 진행률 입력 함수
// progress: 입력한 진행률을 저장할 주소
// 정상 입력은 1, 입력 실패는 0 반환
int readProgress(int *progress)
{
    char text[20]; // 사용자가 입력한 진행률 문자열

    while (1) {
        printf("Progress (0-100): ");

        if (!readLine(text, sizeof(text), 0)) {
            return 0;
        }

        int length = strlen(text); // 입력한 문자열 길이
        int value = 0;             // 숫자로 변환한 진행률
        int valid = 1;             // 숫자만 입력했는지 확인

        // 0~100은 최대 세 자리이므로 긴 숫자는 제외
        if (length > 3) {
            printf("(ERROR) Please enter an integer from 0 to 100.\n");
            continue;
        }

        for (int i = 0; i < length; i++) { // 검사할 문자 위치
            if (text[i] < '0' || text[i] > '9') {
                valid = 0;
                break;
            }

            // 숫자 문자를 정수로 바꾸어 차례대로 합치기
            value = value * 10 + (text[i] - '0');
        }

        if (!valid || value > 100) {
            printf("(ERROR) Please enter an integer from 0 to 100.\n");
            continue;
        }

        *progress = value;
        return 1;
    }
}

// 마감문자열을 비교가능한 시간 값으로 변환하기 함수
// text: 마감 문자열, due: 변환 결과를 저장할 주소
// 유효한 마감이면 1, 잘못된 입력이면 0 반환
int transDeadline(const char text[], time_t *due)
{
    int year, month, day, hour, minute; // 입력에서 읽을 날짜와 시간
    char formatted[30];                // 형식 비교용 문자열

    if (sscanf(text, "%4d-%2d-%2d %2d:%2d",
               &year, &month, &day, &hour, &minute) != 5) {
        return 0;
    }

    // YYYY-MM-DD HH:MM 형식인지 확인
    snprintf(formatted, sizeof(formatted),
             "%04d-%02d-%02d %02d:%02d",
             year, month, day, hour, minute);

    if (strcmp(text, formatted) != 0) {
        return 0;
    }

    if (year < 1970 || year > 9999 ||
        month < 1 || month > 12 ||
        day < 1 || day > 31 ||
        hour < 0 || hour > 23 ||
        minute < 0 || minute > 59) {
        return 0;
    }

    struct tm date = {0}; // 날짜와 시간을 담을 표준 구조체

    date.tm_year = year - 1900;
    date.tm_mon = month - 1;
    date.tm_mday = day;  // day of month: 라이브러리에 정해진 이름
    date.tm_hour = hour;
    date.tm_min = minute;

    time_t result = mktime(&date); // 날짜를 비교 가능한 시간 값으로 변환

    if (result == (time_t)-1) {
        return 0;
    }

    // 2월 30일처럼 자동 보정된 잘못된 날짜 제외
    if (date.tm_year != year - 1900 ||
        date.tm_mon != month - 1 ||
        date.tm_mday != day ||
        date.tm_hour != hour ||
        date.tm_min != minute) {
        return 0;
    }

    *due = result;
    return 1;
}

// 할 일 제목, 마감, step 입력받기 함수
// task: 입력할 할 일 구조체의 주소
int inputTask(struct Task *task)
{
    printf("Title: ");

    if (!readLine(task->title, sizeof(task->title), 0)) {
        return 0;
    }

    while (1) {
        printf("Deadline (0000-00-00 00:00): ");

        if (!readLine(task->deadline, sizeof(task->deadline), 0)) {
            return 0;
        }

        //날짜 형식, 실제 날짜 잘못 입력 시 재입력
        if (!transDeadline(task->deadline, &task->due)) {
            printf("(ERROR) Invalid date or format.\n");
            continue;
        }

        time_t now = time(NULL); //입력 시점의 현재 시각

        if (now == (time_t)-1) {
            printf("(ERROR) Could not get the current time.\n");
            return 0;
        }

        // 현재와 같거나 이미 지난 마감시 재입력
        if (difftime(task->due, now) <= 0) {
            printf("(ERROR) Please enter a future deadline. \n");
            continue;
        }

        //유효한 미래 마감이면 Step 입력으로 이동
        break;
    }

    for (int i = 0; i < 3; i++) { // i: 입력할 Step의 배열 위치
        printf("Step %d: ", i + 1);

        // Step은 내용 없이 Enter만 입력해도 허용
        if (!readLine(task->steps[i], sizeof(task->steps[i]), 1)) {
            return 0;
        }

        task->complete[i] = 0;
    }

    task->overallProgress = 0;

    return 1;
}

// 선택 정렬로 마감이 빠른 순서대로 배열 정리 함수
// todo: 할 일 배열, count: 실제 등록 개수
void sortTasks(struct Task todo[], int count)
{
    for (int i = 0; i < count - 1; i++) { // i: 정렬할 위치
        int earliest = i; // 가장 빠른 마감 항목의 위치

        for (int j = i + 1; j < count; j++) { // j: 비교할 위치
            if (difftime(todo[j].due, todo[earliest].due) < 0) {
                earliest = j;
            }
        }

        // 제목과 Step 등을 포함한 구조체 전체 교환
        if (earliest != i) {
            struct Task temp = todo[i]; // 교환 중 임시 보관
            todo[i] = todo[earliest];
            todo[earliest] = temp;
        }
    }
}

// 마감된 항목을 삭제하고 남은 개수 반환 함수
// todo: 할 일 배열, count: 등록 개수, now: 현재 시각
int deleteExpired(struct Task todo[], int count, time_t now)
{
    int remaining = 0; // 남은 개수이자 다음 저장 위치

    for (int i = 0; i < count; i++) { // i: 검사할 항목 위치
        if (difftime(todo[i].due, now) > 0) {
            // 남길 항목을 배열 앞쪽으로 모으기
            todo[remaining] = todo[i];
            remaining++;
        } else {
            printf("Deleted: %s\n", todo[i].title);
        }
    }

    return remaining;
}

// 등록된 할 일 전체 출력 함수
// todo: 출력할 할 일 배열, count: 등록 개수
void printTasks(const struct Task todo[], int count)
{
    printf("\n==== Your Tasks (%d/%d) ====\n", count, MAX_TASKS);

    for (int i = 0; i < count; i++) { // 출력할 할 일 위치
        printf("\n%d. %s\n", i + 1, todo[i].title);
        printf("Deadline: %s\n", todo[i].deadline);

        // 모든 Step이 비어 있는 항목만 전체 진행률 표시
        if (todo[i].steps[0][0] == '\0' &&
            todo[i].steps[1][0] == '\0' &&
            todo[i].steps[2][0] == '\0') {
            printf("Overall progress: %d%%\n", todo[i].overallProgress);
        }

        for (int j = 0; j < 3; j++) { //출력할 Step 위치
            if (todo[i].steps[j][0] == '\0') {
                continue;
            }

            printf("Step %d: %s (%d%%)\n",
                    j + 1, todo[i].steps[j], todo[i].complete[j]);
        }
    }
}

// 전체 진행 현황 출력 함수
// todo: 조회할 배열, count: 등록 개수
void printProgressSummary(const struct Task todo[], int count)
{
    if (count == 0) {
        printf("\nNo tasks registered.\n");
        return;
    }

    double totalProgress = 0.0; // 할 일별 진행률의 합
    int completedCount = 0;     // 진행률이 100%인 할 일 개수
    int overdueCount = 0;       // 마감이 지난 미완료 할 일 개수
    time_t now = time(NULL);    // 마감 여부를 판단할 현재 시각

    if (now == (time_t)-1) {
        printf("(ERROR) Could not get the current time.\n");
        return;
    }

    for (int i = 0; i < count; i++) { // 계산할 할 일 위치
        int stepCount = 0; // 내용이 있는 Step 개수
        int stepSum = 0;   // Step 진행률의 합

        for (int j = 0; j < 3; j++) { // 검사할 Step 위치
            if (todo[i].steps[j][0] != '\0') {
                stepCount++;
                stepSum += todo[i].complete[j];
            }
        }

        double taskProgress = 0.0; // 현재 할 일의 진행률

        if (stepCount > 0) {
            // 실수 나눗셈으로 소수점까지 계산
            taskProgress = (double)stepSum / stepCount;
        } else {
            taskProgress = todo[i].overallProgress;
        }

        totalProgress += taskProgress;

        if (taskProgress == 100.0) {
            completedCount++;
        } else if (difftime(todo[i].due, now) <= 0) {
            overdueCount++;
        }
    }

    double averageProgress = totalProgress / count; // 전체 평균 진행률
    double stars = averageProgress / 20.0;          // 5점 만점 환산

    printf("\n==== Progress Summary ====\n");
    printf("Based on currently registered tasks.\n");
    printf("Registered tasks: %d\n", count);
    printf("Completed tasks: %d\n", completedCount);
    printf("Overdue unfinished tasks: %d\n", overdueCount);
    printf("Overall progress: %.2f%%\n", averageProgress);
    printf("Star score: %.2f / 5\n", stars);
}

// 항목 선택 함수
// todo: 조회할 배열, count: 등록 개수
// 선택한 배열 위치 반환, 취소입력 실패 또는 빈 목록은 -1 반환
int selectTask(const struct Task todo[], int count)
{
    char number[20]; // 선택할 항목 번호

    if(count == 0) {
        printf("No tasks registered. \n");
        return -1;
    }

    printTasks(todo, count);
    
    while (1) {
        printf("Select task (1-%d, 0 to cancel): ", count);

        if (!readLine(number, sizeof(number), 0)) {
            return -1;
        }

        if (strcmp(number, "0") == 0) {
            return -1;
        }

        //최대 5개이므로 한 자리 번호로 선택
         if (number[1] == '\0' &&
            number[0] >= '1' &&
            number[0] <= '0' + count) {
            return number[0] - '1';
        }

        printf("(ERROR) Invalid task number.\n");
    }
}

// Step 진행률 점검 함수
// todo: 진행률을 변경할 배열, count: 등록 개수
// 변경 완료는 1, 취소 또는 입력 실패는 0 반환
int reviewSteps(struct Task todo[], int count)
{
    int index = selectTask(todo, count); // 점검할 할 일의 배열 위치

    if (index == -1) {
        return 0;
    }

    int stepCount = 0; // 내용이 있는 Step 개수

    for (int i = 0; i < 3; i++) { // 검사할 Step 위치
        if (todo[index].steps[i][0] != '\0') {
            stepCount++;
        }
    }

    struct Task reviewed = todo[index]; // 점검 결과를 임시 보관

    printf("\n--- Step Review ---\n");
    printf("Title: %s\n", reviewed.title);

    // Step이 없으면 할 일 전체의 진행률을 한 번 입력
    if (stepCount == 0) {
        printf("No Steps. Review overall task progress.\n");
        printf("Current progress: %d%%\n", reviewed.overallProgress);

        if (!readProgress(&reviewed.overallProgress)) {
            return 0;
        }

        todo[index] = reviewed;

        printf("Overall progress updated.\n");
        return 1;
    }

    for (int i = 0; i < 3; i++) { // 점검할 Step 위치
        // 비어 있는 Step은 질문하지 않음
        if (reviewed.steps[i][0] == '\0') {
            continue;
        }

        printf("\nStep %d: %s\n", i + 1, reviewed.steps[i]);
        printf("Current progress: %d%%\n", reviewed.complete[i]);

        if (!readProgress(&reviewed.complete[i])) {
            return 0;
        }
    }

    // 모든 입력을 마친 경우에만 실제 항목에 반영
    todo[index] = reviewed;

    printf("Step progress updated.\n");
    return 1;
}

// 항목 수정 함수
// todo: 수정할 배열, count: 등록 개수
// 수정 완료는 1, 취소 또는 입력 실패는 0 반환
int editTask(struct Task todo[], int count)
{
    int index = selectTask(todo, count); // 수정할 배열 위치

    if (index == -1) {
        return 0;
    }

    struct Task edited = {0}; // 수정 내용을 임시 보관

    printf("\n--- Edit Task ---\n");
    printf("Enter the title, deadline and Steps again.\n");

    if(!inputTask(&edited)) {
        return 0;
    }

    // 입력을 모두 마친 뒤 기존 항목 교체
    todo[index] = edited;

    printf("Task updated.\n");
    return 1;
}

// 항목 개별 삭제 함수
// todo: 삭제할 배열, count: 등록 개수의 주소
// 삭제 완료는 1, 취소 또는 입력 실패는 0 반환
int deleteTask(struct Task todo[], int *count)
{
    int index = selectTask(todo, *count); // 삭제할 배열 위치

    if (index == -1) {
        return 0;
    }

    printf("Selected task: %s\n", todo[index].title);

    int answer = askYesNo("Delete this task?"); // 삭제 확인 응답

    if (answer != 1) {
        return 0;
    }

    //뒤의 항목을 한 칸씩 앞으로 이동
    for (int i = index; i < *count -1; i++) { // 이동할 위치
        todo[i] = todo[i + 1];
    }

    (*count)--;
    printf("Task deleted.\n");

    return 1;
}

// 할 일 저장 함수
// todo: 저장할 배열, count 실제 등록 개수
// 성공하면 1, 실패하면 0 반환
int saveTasks(const struct Task todo[], int count)
{
    FILE *file = fopen(DATA_FILE, "wb"); //이진 파일 쓰기

    if (file == NULL) {
        printf("(ERROR) Could not open the save file.\n");
        return 0;
    }

    // 개수를 저장한 다음 배열 전체를 한 묶음으로 저장
    if (fwrite(&count, sizeof(count), 1, file) != 1 ||
        fwrite(todo, sizeof(struct Task) *MAX_TASKS, 1, file) != 1) {
        printf("(ERROR) Could not save tasks. \n");
        fclose(file);
        return 0;
        }

        if (fclose(file) != 0) {
            printf("(ERROR) Could not finish saving.\n");
            return 0;
        }

        printf("Saved %d task(s).\n", count);
        return 1;
}

// 파일 불러오기 함수
// todo: 복원할 배열, count: 등록개수를 저장할 주소
// 성공하면 1, 실패하거나 파일이 없으면 0 반환
int loadTasks(struct Task todo[], int *count)
{
    FILE *file = fopen(DATA_FILE, "rb"); // 이진 파일 읽기

    if (file == NULL) {
        printf("Could not open a saved file. \n");

        // 파일이 없는 첫 실행인지 다른 오류인지는 구분하지 않는다
        // 빈 목록으로 시작할지 사용자에게 확인
        return askYesNo("Start a new list?") == 1;
    }

    int savedCount = 0; // 파일에 저장된 등록 개수
    struct Task loaded[MAX_TASKS] = {0}; // 읽은 내용을 임시 보관

    // 저장할 때와 같은 순서와 크기로 읽기
    if (fread(&savedCount, sizeof(savedCount), 1, file) != 1 ||
    savedCount < 0 || savedCount > MAX_TASKS ||
    fread(loaded, sizeof(loaded), 1, file) != 1) {
    printf("(ERROR) Could not read saved tasks.\n");
    fclose(file);
    return 0;
    }

    fclose(file);

    for (int i = 0; i < savedCount; i++) { // 복원할 항목 위치
        todo[i] = loaded[i];
    }

    *count = savedCount;
    printf("Loaded %d task(s).\n", *count);
    return 1;
}

// 프로그램 메인 함수
int main(void)
{
    struct Task todo[MAX_TASKS] = {0}; // 최대 5개의 할 일 저장 공간
    int count = 0; // 실제 등록 개수
    char menu[20]; // 사용자가 선택한 메뉴 번호

    // 시작할 때 저장된 데이터 한 번 불러오기
    if (!loadTasks(todo, &count)) {
        return 1;
    }

    sortTasks(todo, count);
    
    // 선택한 기능을 실행한 뒤 다시 메뉴 표시
    while(1) {
        printf("\n ==== Step-By-Step ====\n");
        printf("1. Add task\n");
        printf("2. View tasks\n");
        printf("3. Edit task\n");
        printf("4. Delete task\n");
        printf("5. Step Review\n");
        printf("6. Progress Summary\n");
        printf("0. Save and exit\n");
        printf("Select menu: ");

        if (!readLine(menu, sizeof(menu), 0)) {
            break;
        }

        if(strcmp(menu, "1") == 0) {
            // 등록 공간이 가득 차면 만료 항목 삭제 여부 확인
            if (count == MAX_TASKS) {
                int answer = askYesNo( // 삭제 질문에 대한 응답
                    "Storage is full. Delete expired tasks and add a new task?"
                );

                if (answer == -1) {
                    break;
                }

                if (answer == 0) {
                    //삭제를 원하지 않으면 메뉴로 돌아감
                    continue;
                }

                time_t now = time(NULL); // 만료 판단용 현재 시각

                if (now == (time_t)-1) {
                    printf("(ERROR) Could not get the current time.\n");
                    continue;
                }

                count = deleteExpired(todo, count, now);

                if (count == MAX_TASKS) {
                    printf("(ERROR) No expired tasks. Cannot add a new task.\n");
                    continue;
                }

                // 삭제 결과를 먼저 파일에 반영
                if(!saveTasks(todo, count)) {
                    return 1;
                }
            }

            struct Task newTask = {0}; // 새 할 일 임시 저장 공간

            printf("\n--- Add Task ---\n");
            printf("Available slots: %d/%d\n", MAX_TASKS - count, MAX_TASKS);

            if (!inputTask(&newTask)) {
                break;
            }

            // 입력이 완료된 할 일만 배열에 등록
            todo[count] = newTask;
            count++;

            sortTasks(todo, count);

            // 새 항목 등록 후 파일 저장
            if (!saveTasks(todo, count)) {
                return 1;
            }

            printTasks(todo, count);
            //아래에서 반복이 끝나면 다시 메뉴 표시

        } else if (strcmp(menu, "2") == 0) {
            // 목록 출력 후 메뉴로 돌아감
            printTasks(todo, count);

        } else if (strcmp(menu, "3") == 0) {
            if (editTask(todo, count)) {
                //마감 수정 결과를 반영해 다시 정렬
                sortTasks(todo, count);

                if(!saveTasks(todo, count)) {
                    return 1;
                }

                printTasks(todo, count);
            }

        } else if (strcmp(menu, "4") == 0) {
            if (deleteTask(todo, &count)) {
                if (!saveTasks(todo, count)) {
                    return 1;
                }

                printTasks(todo, count);
            }

        } else if (strcmp(menu, "5") == 0) {
            if (reviewSteps(todo, count)) {
                // 진행률을 변경한 뒤 파일에 저장
                if (!saveTasks(todo, count)) {
                    return 1;
                }

                printTasks(todo, count);
            }

        } else if (strcmp(menu, "6") == 0) {
            // 현재 목록의 진행 현황을 계산하고 메뉴로 돌아감
            printProgressSummary(todo, count);
            
        } else if (strcmp(menu, "0") ==0) {
            // 반복문 종료 후 파일 저장으로 이동
            break;

        } else {
            printf("(ERROR) Please enter 1, 2, 3, 4, 5, 6 or 0.\n");
        }
    }

    // 메뉴 반복을 마친 뒤 저장하고 프로그램 종료
    if (!saveTasks(todo, count)) {
        return 1;
    }

    printf("\nProgram ended.\n");
    return 0;
}


/* 포인트 1: 할 일 정보를 함께 유지하는 마감순 정렬
관련 코드: struct Task, sortTasks
제목·마감·Step·진행률을 구조체 하나로 묶어 관리한다.
선택 정렬에서 구조체 전체를 교환하므로,
정렬 후에도 각 할 일에 연결된 정보가 함께 이동한다.
*/

/* 포인트 2: 진행률 점검에서 별점 계산으로 이어지는 흐름
관련 코드: readProgress, reviewSteps, printProgressSummary
0~100의 정수만 입력받고, 내용이 있는 Step만 점검한다.
Step이 모두 비어 있으면 할 일 전체 진행률을 입력받는다.
할 일별 진행률을 구한 뒤, 각 할일을 같은 비중으로 평균 내고
20으로 나누어 5점 만점의 Star Score로 표시한다.
*/

/* 포인트 3: 종료 후에도 유지되는 할 일과 진행률
관련 코드: saveTasks, loadTasks, main
등록 개수와 할 일 배열을 같은 순서와 크기로 저장하고 읽는다.
등록·수정·삭제·진행률 변경 후 저장 함수를 호출하고,
다음 실행에서 저장한 할 일과 진행률을 복원한다.
*/