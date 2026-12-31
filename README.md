*This project has been created as part of the 42 curriculum by chan, mkim2.*

# minishell

C로 구현한 작은 Unix 셸입니다. 명령어 한 줄을 읽어 토큰으로 나누고, 명령 구조로 바꾼 뒤, `fork`, `execve`, `pipe`, `dup2`로 실행합니다. `bash`의 기본 동작을 기준으로 만들었습니다.

**목차:** [개요](#개요) · [기술 스택](#기술-스택) · [역할](#역할) · [실행 방법](#실행-방법) · [사용 예시](#사용-예시) · [구조도](#구조도) · [핵심 구현](#핵심-구현) · [트러블슈팅](#트러블슈팅) · [bash와 다른 점](#bash와-다른-점) · [AI 활용](#ai-활용)

## 개요

터미널에 `ls | wc -l`을 입력하면 프로세스 두 개가 만들어지고, 한쪽의 출력이 다른 쪽의 입력으로 이어지고, 셸은 둘이 끝날 때까지 기다립니다. 이 과정을 운영체제가 제공하는 시스템 콜만으로 직접 구현하는 것이 과제입니다.

| 항목 | 내용 |
|---|---|
| 과정 | 42경산 본과정 과제 |
| 인원 | 2명 |
| 규모 | C 소스 파일 50개, 내장 명령어 7개 |
| 핵심 주제 | 프로세스 생성과 종료 상태, 파일 디스크립터, 파이프, 시그널 |

**지원 기능**

- 외부 명령 실행: `PATH` 탐색, 절대 경로, 상대 경로
- 여러 명령을 잇는 파이프 `|`
- 리다이렉션 `<`, `>`, `>>`와 heredoc `<<`
- 작은따옴표와 큰따옴표, 환경 변수 `$VAR`, 직전 종료 상태 `$?`
- 내장 명령어: `echo -n`, `cd`, `pwd`, `export`, `unset`, `env`, `exit`
- 시그널: `Ctrl-C`, `Ctrl-D`, `Ctrl-\`
- 명령 히스토리

## 기술 스택

| 기술 | 쓰인 곳 |
|---|---|
| C | 전체 구현. 시스템 콜을 직접 호출하고 메모리를 직접 관리합니다. |
| GNU Readline | 프롬프트 입력, 줄 편집, 히스토리 |
| POSIX 시스템 콜 | `fork`, `execve`, `waitpid`로 프로세스를, `pipe`, `dup2`, `open`으로 입출력을, `signal`로 시그널을 다룹니다. |
| Make | 빌드. `-Wall -Wextra -Werror`로 경고도 오류로 처리합니다. |

## 역할

| 담당 | 구현 범위 |
|---|---|
| **Minsu Kim (mkim2)** | 실행부: 외부 명령 실행, `PATH` 탐색, 파이프라인, 리다이렉션, heredoc, 내장 명령어 7개, 시그널 |
| chan | 파싱부: 렉서, 파서, 문법 검사, 변수 확장 |

`executor.c`, `pipe.c`, `heredoc.c`, `heredoc_utils.c`는 mkim2가 작성한 뒤 chan이 함께 수정했습니다. 두 부분은 `t_cmd` 구조체로 연결됩니다. 파싱부가 이 구조체를 만들고, 실행부는 이것만 보고 동작합니다.

## 실행 방법

### 1. 준비

C 컴파일러, `make`, GNU Readline 개발 패키지가 필요합니다. Ubuntu 기준입니다.

```bash
sudo apt install build-essential libreadline-dev
```

### 2. 빌드와 실행

```bash
git clone https://github.com/minsui/42_minishell.git
cd 42_minishell
make
./minishell
```

`minishell$` 프롬프트가 나오면 명령을 입력합니다. `exit` 또는 `Ctrl-D`로 끝냅니다.

| 명령 | 하는 일 |
|---|---|
| `make` | 빌드 |
| `make clean` | 오브젝트 파일 삭제 |
| `make fclean` | 오브젝트 파일과 실행 파일 삭제 |
| `make re` | 처음부터 다시 빌드 |

## 사용 예시

**파이프와 종료 상태**

```text
minishell$ echo hello world | cat | wc -w
2
minishell$ nosuch
minishell: nosuch: command not found
minishell$ echo $?
127
```

**리다이렉션, 따옴표, 환경 변수**

```text
minishell$ export NAME=42
minishell$ echo "hi $NAME" > out.txt
minishell$ echo '$NAME' >> out.txt
minishell$ cat < out.txt
hi 42
$NAME
```

**heredoc**

```text
minishell$ cat << EOF
> home: $HOME
> EOF
home: /home/user
```

## 구조도

### 전체 흐름

```mermaid
flowchart TD
    A["readline으로 한 줄 입력"] --> B["렉서: 토큰으로 분리"]
    B --> C{"문법 검사"}
    C -- 오류 --> X["오류 메시지 출력"] --> A
    C -- 통과 --> D["확장: $VAR, $? 치환"]
    D --> E["파서: t_cmd 리스트 생성"]
    E --> H["heredoc 입력 받기"]
    H --> F{"명령이 2개 이상?"}
    F -- 예 --> G["파이프라인: 명령마다 fork"]
    F -- 아니요 --> I{"내장 명령어?"}
    I -- 예 --> J["셸 프로세스에서 실행"]
    I -- 아니요 --> K["fork 후 execve"]
    G --> L["종료 상태를 $?에 저장"]
    J --> L
    K --> L
    L --> A
```

### 파싱 결과

`cat < in.txt | grep hi >> out.txt`는 다음과 같은 `t_cmd` 리스트가 됩니다.

```mermaid
flowchart LR
    A["<b>t_cmd</b><br/>argv: cat<br/>infile: in.txt"] -->|next| B["<b>t_cmd</b><br/>argv: grep, hi<br/>outfile: out.txt<br/>append: 1"]
    B -->|next| C["NULL"]
```

### 파이프라인 실행

`ls | wc -l`을 실행할 때의 순서입니다.

```mermaid
sequenceDiagram
    participant S as 셸 (부모)
    participant L as 자식 1 (ls)
    participant W as 자식 2 (wc)
    S->>S: pipe(fd)
    S->>L: fork
    L->>L: 표준 출력을 fd[1]에 연결, 원본 fd 닫기
    S->>S: fd[1] 닫기, fd[0]은 다음 명령용으로 보관
    S->>W: fork
    W->>W: 표준 입력을 fd[0]에 연결, 원본 fd 닫기
    S->>S: fd[0] 닫기
    L-->>W: 파이프로 출력 전달
    L->>S: 종료 (쓰기 쪽이 모두 닫혀 wc가 EOF를 받음)
    W->>S: 종료 (이 값이 $?가 됨)
```

### 폴더 구조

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

## 핵심 구현

### 글자마다 따옴표 정보 기록 (파싱부)

`'$A'"$A"`처럼 한 단어 안에 따옴표가 섞이면 단어 단위 정보만으로는 어디를 확장할지 알 수 없습니다. 그래서 렉서가 따옴표를 떼면서 글자마다 `N`(없음), `S`(작은따옴표), `D`(큰따옴표)를 `quote_map`에 적습니다. 확장 단계는 `S`로 표시된 `$`만 건너뜁니다. (`lexer_quote.c`, `expand_variable.c`)

### 명령 찾기와 종료 상태 (실행부)

이름에 `/`가 있으면 그 경로를 바로 쓰고, 없으면 `PATH`를 `:`로 나눠 앞에서부터 실행 가능한 파일을 찾습니다. (`path.c`)

| 상황 | `$?` |
|---|---|
| 정상 종료 | 프로그램이 돌려준 값 |
| 명령을 찾지 못함 | 127 |
| 찾았지만 실행할 수 없음 (예: 디렉터리) | 126 |
| 시그널로 종료 | 128 + 시그널 번호 |

### 내장 명령어를 실행하는 위치 (실행부)

`cd`나 `export`를 자식 프로세스에서 실행하면 바뀐 디렉터리와 환경 변수가 자식과 함께 사라집니다. 그래서 단독으로 쓴 내장 명령어는 셸 프로세스에서 직접 실행합니다. 이때 리다이렉션이 셸의 입출력까지 바꾸지 않도록, 표준 입출력을 `dup`으로 저장했다가 실행 후 되돌립니다. (`run_builtin_in_parent`, `executor_utils.c`)

파이프라인 안에서는 `bash`처럼 자식에서 실행합니다. `export Z=5 | cat`을 실행해도 셸의 `Z`는 바뀌지 않습니다.

### heredoc 취소 (실행부)

heredoc 입력은 별도의 자식 프로세스가 받아 파이프로 넘깁니다. 입력 중에 `Ctrl-C`를 누르면 자식만 종료되고, 셸은 `$?`를 130으로 저장한 뒤 프롬프트로 돌아옵니다. (`fill_heredoc_pipe`, `heredoc.c`)

### 상황에 따른 시그널 처리 (실행부)

| 상황 | `Ctrl-C` | `Ctrl-\` |
|---|---|---|
| 프롬프트 | 새 줄에 프롬프트 표시, `$?` = 130 | 무시 |
| 명령 실행 중 | 자식만 종료, `$?` = 130 | 자식만 종료, `$?` = 131 |
| heredoc 입력 중 | 입력 취소, `$?` = 130 | 무시 |

명령을 실행하는 동안 부모는 시그널을 무시하고, 자식은 기본 동작으로 되돌립니다. (`signals.c`)

## 트러블슈팅

### 파이프를 쓰면 셸이 멈추는 문제

| 단계 | 내용 |
|---|---|
| **문제** | `ls \| wc -l`처럼 파이프를 쓴 명령이 끝나지 않고 셸이 멈췄습니다. |
| **원인** | 파이프를 읽는 프로세스는 쓰기 쪽 fd가 **모든 프로세스에서** 닫혀야 EOF를 받습니다. 부모인 셸이 쓰기 쪽을 열어 두고 있어서 `wc`가 입력을 계속 기다렸습니다. |
| **해결** | 부모는 자식을 만든 직후 `fd[1]`을 닫고, 읽기 쪽 `fd[0]`만 다음 명령에 넘깁니다. 자식은 `dup2`로 연결한 뒤 원본 fd를 닫습니다. |
| **결과** | 닫는 코드를 빼면 5초가 지나도 끝나지 않고, 넣으면 약 7ms 만에 끝납니다. |

관련 코드는 `fork_one_cmd`(`pipe.c`)와 `connect_pipes`(`pipe_child.c`)입니다.

**직접 재현하기:** `fork_one_cmd`에서 `close(fd[1]);` 한 줄을 지우고 다시 빌드한 뒤 실행합니다.

```bash
echo 'ls | wc -l' | timeout 5 ./minishell; echo $?   # 124면 시간 초과
```

시간은 Linux에서 측정했으며 환경에 따라 달라집니다.

## bash와 다른 점

- `&&`, `||`, 와일드카드, 명령 치환은 과제 범위가 아니어서 지원하지 않습니다.
- 따옴표 없는 변수 값에 공백이 있어도 여러 인자로 나누지 않습니다.
- 한 명령에 같은 방향의 리다이렉션이 여러 개면 마지막 것만 적용합니다. `echo a > p > q`는 `q`만 만듭니다.
- heredoc 구분자를 따옴표로 감싸도 본문의 변수를 확장합니다.
- 파이프라인 안의 `command not found` 메시지는 표준 에러가 아닌 표준 출력으로 나갑니다.
- `Ctrl-D`로 끝내면 직전 명령의 결과와 관계없이 종료 코드가 0입니다.

## AI 활용

| 어디에 | 도구 | 사용한 방식 |
|---|---|---|
| 파싱부 | ChatGPT | 렉서와 파서의 설계 설명 정리 |
| 실행부 | Claude | 구현과 디버깅 과정에서 `fork`, `pipe`, `dup2` 개념 학습, `bash`와의 동작 비교 |
| 문서 | Claude | README 작성, 문서에 적은 동작과 시간 확인 |

## 참고 자료

- Linux man page: `fork(2)`, `execve(2)`, `pipe(2)`, `dup2(2)`, `waitpid(2)`, `signal(7)`
- 42 minishell 과제 문서
