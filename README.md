*This project has been created as part of the 42 curriculum by chan, mkim2.*

# minishell

C로 구현한 작은 Unix 셸입니다. 명령어 한 줄을 읽어 토큰으로 나누고, 명령 구조로 바꾼 뒤, `fork`, `execve`, `pipe`, `dup2`로 실행합니다. `bash`의 기본 동작을 기준으로 만들었습니다.

- **과정:** 42경산 본과정 과제
- **인원:** 2명
- **언어 및 라이브러리:** C, GNU Readline
- **핵심 주제:** 프로세스 생성과 종료 상태, 파일 디스크립터, 파이프, 시그널

## 역할

| 담당 | 구현 범위 |
|---|---|
| **Minsu Kim (mkim2)** | 실행부: 외부 명령 실행, `PATH` 탐색, 파이프라인, 리다이렉션, heredoc, 내장 명령어 7개, 시그널 |
| chan | 파싱부: 렉서, 파서, 문법 검사, 변수 확장 |

`executor.c`, `pipe.c`, `heredoc.c`, `heredoc_utils.c`는 mkim2가 작성한 뒤 chan이 함께 수정했습니다.

## 주요 기능

- 외부 명령 실행: `PATH` 탐색, 절대 경로, 상대 경로
- 여러 명령을 잇는 파이프 `|`
- 리다이렉션 `<`, `>`, `>>`와 heredoc `<<`
- 작은따옴표와 큰따옴표, 환경 변수 `$VAR`, 직전 종료 상태 `$?`
- 내장 명령어: `echo -n`, `cd`, `pwd`, `export`, `unset`, `env`, `exit`
- 시그널: `Ctrl-C`, `Ctrl-D`, `Ctrl-\`
- 명령 히스토리

## 빌드와 실행

GNU Readline 개발 패키지가 필요합니다. Ubuntu에서는 `sudo apt install libreadline-dev`로 설치합니다.

```bash
make
./minishell
```

```text
minishell$ echo hello world | cat | wc -w
2
minishell$ cat << EOF
> home: $HOME
> EOF
home: /home/user
minishell$ nosuch
minishell: nosuch: command not found
minishell$ echo $?
127
```

## 동작 흐름

```mermaid
flowchart LR
    A[readline] --> B[렉서]
    B --> C[문법 검사]
    C --> D[변수 확장]
    D --> E[파서]
    E --> F{명령이 2개 이상?}
    F -- 예 --> G[파이프라인<br/>명령마다 fork]
    F -- 아니요 --> H{내장 명령어?}
    H -- 예 --> I[셸 프로세스에서 실행]
    H -- 아니요 --> J[fork 후 execve]
```

파서는 입력을 `t_cmd` 연결 리스트로 만듭니다. 노드 하나가 명령 하나이고, 실행부는 이 구조만 보고 동작합니다.

## 구현하면서 중요했던 점

### 1. 파이프의 쓰기 쪽 fd 닫기

파이프를 읽는 프로세스는 쓰기 쪽 fd가 **모든 프로세스에서** 닫혀야 EOF를 받습니다. 한 곳이라도 열려 있으면 `cat`이나 `wc` 같은 명령이 입력을 계속 기다려 셸이 멈춥니다.

- 부모는 자식을 만든 직후 쓰기 쪽 `fd[1]`을 닫고, 읽기 쪽 `fd[0]`만 다음 명령에 넘깁니다. 다 쓴 이전 읽기 쪽 fd도 닫습니다. (`fork_one_cmd`, `srcs/executor/pipe.c`)
- 자식은 `dup2`로 표준 입출력에 연결한 뒤 원본 fd를 닫습니다. (`connect_pipes`, `srcs/executor/pipe_child.c`)

모든 자식을 만든 다음 한꺼번에 `wait`하므로 명령들이 동시에 실행됩니다. `yes | head -1`처럼 앞 명령이 끝없이 출력하는 경우도 정상 종료합니다. `$?`에는 마지막 명령의 종료 상태를 저장합니다.

### 2. 내장 명령어를 실행하는 위치

`cd`나 `export`를 자식 프로세스에서 실행하면 바뀐 디렉터리와 환경 변수가 자식과 함께 사라집니다. 그래서 단독으로 쓴 내장 명령어는 셸 프로세스에서 직접 실행합니다. 이때 리다이렉션이 셸의 입출력까지 바꾸지 않도록, 표준 입출력을 `dup`으로 저장했다가 실행 후 되돌립니다. (`run_builtin_in_parent`, `srcs/executor/executor_utils.c`)

### 3. heredoc 취소

heredoc 입력은 별도의 자식 프로세스가 받아 파이프로 넘깁니다. 입력 중에 `Ctrl-C`를 누르면 자식만 종료되고, 셸은 `$?`를 130으로 저장한 뒤 프롬프트로 돌아옵니다. (`fill_heredoc_pipe`, `srcs/executor/heredoc.c`)

### 4. 상황에 따른 시그널 처리

| 상황 | `Ctrl-C` | `Ctrl-\` |
|---|---|---|
| 프롬프트 | 새 줄에 프롬프트 표시, `$?` = 130 | 무시 |
| 명령 실행 중 | 자식만 종료, `$?` = 130 | 자식만 종료, `$?` = 131 |
| heredoc 입력 중 | 입력 취소, `$?` = 130 | 무시 |

명령을 실행하는 동안 부모는 시그널을 무시하고, 자식은 기본 동작으로 되돌립니다. (`srcs/signals/signals.c`)

## 폴더 구조

```text
includes/minishell.h   공용 구조체와 함수 선언
srcs/
├── main.c             입력을 읽고 실행하는 반복문
├── lexer/             토큰 분리, 따옴표 처리
├── syntax/            파이프, 리다이렉션, 따옴표 문법 검사
├── expand/            $VAR, $? 확장
├── parser/            토큰을 t_cmd 리스트로 변환
├── executor/          실행, 파이프, 리다이렉션, heredoc, PATH 탐색
├── builtin/           내장 명령어와 환경 변수 관리
├── signals/           시그널 설정
└── utils/             문자열 함수와 메모리 정리
```

## bash와 다른 점

- `&&`, `||`, 와일드카드, 명령 치환은 과제 범위가 아니어서 지원하지 않습니다.
- 따옴표 없는 변수 값에 공백이 있어도 여러 인자로 나누지 않습니다.
- 한 명령에 같은 방향의 리다이렉션이 여러 개면 마지막 것만 적용합니다. `echo a > p > q`는 `q`만 만듭니다.
- heredoc 구분자를 따옴표로 감싸도 본문의 변수를 확장합니다.
- 파이프라인 안의 `command not found` 메시지는 표준 에러가 아닌 표준 출력으로 나갑니다.

## AI 활용

- 파싱부: 설계 설명을 정리하는 데 ChatGPT를 사용했습니다.
- 실행부: `fork`, `pipe`, `dup2`의 개념 학습, `bash`와의 동작 비교, README 작성에 Claude를 사용했습니다.
