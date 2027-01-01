# Digital Power Control on the TMS320F28377D

[Start in English](#start-in-english) · [한국어로 시작하기](#한국어로-시작하기) · [Run a lab / 실습 실행](#run-a-lab--실습-실행) · [All articles / 전체 목차](#all-articles--전체-목차)

## Start in English

A charge request has been acknowledged. One control tick later, the calculation still uses the reference for a rest interval. Where would you look first?

If you can follow a C function and an interrupt, start with the [three diagrams in Part 00](00-overview/ARTICLE.md). Parts 01–18 follow a request through a dual-core battery controller. Parts 19–34 examine what changes when you move the software, update it, measure the inputs or investigate a failure. Each numbered lab runs independently on a computer.

### Three cases worth opening first

- **[15 · A reference survives a step change](15-stale-reference/ARTICLE.md)** — Both host replays end at `B/CC/6`. With the same delayed write, [the first read at t=6](15-stale-reference/tests/test_reference.c) sees `A/REST/0` under periodic repair. [Replay the snapshot policy](15-stale-reference/README.md#late-snapshot--exit-0) and the first read already sees `B/CC/6`. [What does that extra copy cost?](15-stale-reference/ADR.md)
- **[26 · From shunt to signed current](26-shunt-current/ARTICLE.md)** — I worked on the sensing circuit, signal conditioning and input to the digital signal processor (DSP). Try the zero and discharge rows together. A zero-offset error and reversed polarity can both give the wrong sign near zero, yet they leave different evidence across the range.
- **[33 · What remains conductive with PWM off?](33-back-to-back-mosfets/ARTICLE.md)** — Trace the two polarities through a pair of opposing MOSFETs. Then compare the state with both off against the case with one shorted in the model. The surviving diode helps explain why a software stop alone cannot prove that current is blocked in both directions.

### Follow three paths

1. **Control cycle** — Acquisition → calibration and filtering → reference selection → current-loop calculation → compare write → eligible PWM load. Record the age of the sample and the load event separately. The calculation can consume a previous result while the next conversion is under way.
2. **Command and report** — Host request → CPU2 acceptance → interprocessor communication (IPC) → CPU1 procedure → control tick. Follow the return path from feedback through reporting and accumulation to the host. A reply, a buffer release and a displayed current answer different questions.
3. **Fault and stop** — Detection → stop request → state transition → output action → evidence of current decay. Check any independent hardware trip separately. A normal step ending and a fault can require different conditions before restart.

### How to read the evidence

The firmware I reviewed assigns a pair of PWM modules to a logical channel. In one control path a duty stays at a baseline while the other receives a bounded adjustment. That observation helps explain the differential model. It leaves terminal wiring, isolation and the destination of discharge energy open. **Positive current enters the battery’s positive terminal** in these exercises.

[Part 08](08-filter-delay/ARTICLE.md) shows another decision visible in source. Early in a step, a moving average can replace the candidate feedback from a low-pass calculation. Tracing the final assignment tells us which value the controller can read. A measured step response would require separate evidence.

Earlier records describe a lingering reference. A separate source review found conditional reassignment. The available evidence cannot establish a particular fix or its outcome. Each architecture decision record (ADR) explains a choice in the public exercise, the cost of an alternative and when to revisit it. The inputs are synthetic. A passing run says nothing about measured timing, protection performance or the cause of hardware damage.

## 한국어로 시작하기

충전 명령에 대한 응답을 받았다. 그런데 바로 다음 제어 연산은 여전히 휴지 구간의 전류 기준을 읽는다. 어디부터 확인하면 좋을까?

C 함수 호출과 인터럽트를 따라갈 수 있다면 [00편의 흐름도 세 장](00-overview/ARTICLE.ko.md)부터 펼쳐 보자. 01–18편은 두 코어가 배터리 제어 요청을 처리하는 과정을 따라간다. 19–34편에서는 칩 이관과 업데이트, 입력 측정, 고장 조사 때 어떤 가정을 다시 살펴야 하는지 다룬다. 각 실습은 PC에서 독립적으로 실행할 수 있다.

### 먼저 읽을 세 편

- **[15 · 새 단계에서 이전 전류 기준을 읽었다면](15-stale-reference/ARTICLE.ko.md)** — 두 PC 실습 모두 끝값은 `B/CC/6`이다. 늦은 쓰기가 끼어들면 주기적 재대입 방식에서는 [t=6의 첫 연산](15-stale-reference/tests/test_reference.c)이 `A/REST/0`을 읽는다. 같은 입력을 [묶음 교체 방식](15-stale-reference/README.md#late-snapshot--exit-0)으로 재생하면 처음부터 `B/CC/6`을 읽는다. [사본을 둘 공간과 재사용 규칙](15-stale-reference/ADR.md)이 필요한 이유다.
- **[26 · 션트에서 부호 있는 전류까지](26-shunt-current/ARTICLE.ko.md)** — 직접 맡았던 전류 감지 회로와 신호 조정, 디지털 신호 프로세서(DSP) 입력을 따라간다. 영점과 방전 입력을 함께 보자. 영점이 밀려도, 극성이 뒤집혀도 0 근처에서는 부호가 틀릴 수 있다. 범위를 넓혀 보면 두 오류의 차이가 보인다.
- **[33 · PWM을 꺼도 남는 전류 경로](33-back-to-back-mosfets/ARTICLE.ko.md)** — 역직렬 MOSFET 두 개에 걸리는 전압의 극성을 바꿔 가며 경로를 짚는다. 모형에서 두 소자가 모두 꺼진 경우와 하나가 단락된 경우를 비교한다. 남은 다이오드의 방향을 보면 소프트웨어 정지 기록만으로 양방향 전류 차단을 판단하기 어려운 이유가 보인다.

### 세 가지 흐름

1. **제어 한 주기** — 수집 → 보정과 필터링 → 기준 선택 → 전류 제어 연산 → 비교값 기록 → 유효한 PWM 반영 시점. 다음 변환이 진행되는 동안 앞선 결과로 연산할 수 있다. 표본을 얻은 지 얼마나 지났는지와 비교값이 언제 반영됐는지를 따로 적는다.
2. **명령과 보고** — 호스트 요청 → CPU2 접수 → 코어 간 통신(IPC) → CPU1의 전환 절차 → 제어 틱. 돌아오는 길은 피드백이 보고와 누산을 거쳐 호스트에 도착할 때까지 따라간다. 명령 응답, 버퍼 반환, 화면의 전류값이 각각 무엇을 입증하는지 구분한다.
3. **고장과 정지** — 검출 → 정지 요청 → 상태 전환 → 출력 동작 → 전류가 줄었다는 증거. 독립된 하드웨어 차단 경로가 있다면 따로 확인한다. 정상적으로 단계를 마친 경우와 고장으로 멈춘 경우는 다시 시작할 조건이 다를 수 있다.

### 근거를 읽는 기준

검토한 펌웨어에서는 한 논리 채널에 PWM 모듈 한 쌍을 배정한다. 한 제어 경로에서는 한쪽 듀티를 기준값에 두고 다른 쪽에 한도를 둔 조정량을 더한다. 차동 모델을 이해하는 단서다. 실제 단자 배선과 절연, 방전 에너지가 어디로 가는지는 미확인이다. 실습에서는 **배터리 양극으로 들어가는 충전 전류를 양수**로 둔다.

[08편](08-filter-delay/ARTICLE.ko.md)에서는 소스에서 확인한 또 다른 선택을 다룬다. 단계 초기에 이동평균값이 저역 통과 필터가 계산해 둔 피드백 후보를 덮어쓸 수 있다. 마지막 대입을 따라가면 제어기가 어떤 값을 읽을 수 있는지 보인다. 실제 계단 응답을 알려면 별도의 측정이 필요하다.

이전 기준이 남았다는 조사 기록과 조건에 따라 기준을 다시 쓰는 소스를 별도로 확인했다. 특정 수정이 적용됐는지, 적용됐다면 문제가 해결됐는지는 확인할 수 없다. 각 설계 결정 기록(ADR)은 공개 실습에서 선택한 방법과 대안의 비용, 다시 검토할 조건을 설명한다. 입력은 모두 합성 자료다. 실습 결과로 실기 타이밍과 보호 성능, 부품 파손 원인을 판정할 수 없다.

## Reading paths · 학습 경로

| Goal / 읽는 목적 | Order / 추천 순서 | What to keep / 남길 기록 |
| --- | --- | --- |
| Power stage and control / 전력단과 제어 | [01](01-buck-basics/ARTICLE.md)–03 → 04–06 → 07–08 → 09–12 | Current sign, sample age and duty update / 전류 부호, 표본 취득 후 경과 시간, 듀티 반영 시점 |
| One command / 명령 하나 추적 | [10](10-cc-cv-transition/ARTICLE.md)–11 → 13–16 → 17–18 | First mismatch along the path / 경로에서 처음 어긋난 지점 |
| Migration and updates / 이관과 업데이트 | [04](04-dual-core-startup/ARTICLE.md) → 19–21 → 22–25 | Binary compatibility and bootable image pairs / 바이너리 호환성과 부팅 가능한 이미지 쌍 |
| Measurement / 계측 | [03](03-differential-output/ARTICLE.md) → 06–10 → 20 → 26–29 | Error from the sensor to the controller / 센서부터 제어 입력까지의 오차 |
| Timing and protection / 시간과 보호 | [11](11-pwm-update/ARTICLE.md) → 17–18 → 26 → 30–34 | Deadlines, possible current paths and gaps in evidence / 마감 시각, 가능한 전류 경로, 빠진 증거 |

## Terms · 용어

| Term | English | 한국어 |
| --- | --- | --- |
| Request / reference | The host requests a target. The controller uses the reference selected for this tick. | 호스트가 목표를 지령한다. 제어기는 이번 틱에 선택한 기준값으로 연산한다. |
| CC / CV | Constant current / constant voltage. In CV the voltage loop may select the current reference. | 정전류 / 정전압. 정전압 운전에서는 전압 루프가 전류 기준을 정할 수 있다. |
| ADC / CLA | Analog-to-digital converter / Control Law Accelerator. Check when a result becomes available to the reader. | 아날로그 디지털 변환기 / 제어 연산 가속기. 결과를 언제부터 읽을 수 있는지 확인한다. |
| ISR / IPC | Interrupt service routine / interprocessor communication. Check which context owns a value. | 인터럽트 처리 루틴 / 코어 간 통신. 어느 실행 경로가 값을 바꿀 수 있는지 본다. |
| PWM / shadow load | Pulse-width modulation / transfer of a staged value into the active register. | 펄스 폭 변조 / 미리 쓴 값을 활성 레지스터에 옮기는 동작. |
| ABI | Application binary interface. Separately compiled objects must agree on binary conventions. | 응용 프로그램 바이너리 인터페이스. 따로 컴파일한 코드가 같은 규약을 따라야 한다. |

## Run a lab · 실습 실행

### C11 on the host · PC에서 C11 실행

All 34 labs include C source and tests. Start with the delayed write in Part 15. The two policies finish with the same value, so watch what the first tick reads. Across the labs, C uses built-in synthetic records to expose arithmetic, state and buffer ownership. Python lets you edit the input files and replay the reference calculation.

01–34편 모두 C 소스와 테스트를 제공한다. 15편에서는 두 방식의 끝값이 같으므로 첫 번째 틱에서 읽는 값에 주목하자. C에서는 내장한 합성 입력으로 계산과 상태 전이, 버퍼 소유권을 따라간다. 입력 파일을 직접 바꿔 기준 계산을 다시 실행할 때는 Python을 쓸 수 있다.

| Lab / 실습 | C11 | Tests / 시험 |
| --- | --- | --- |
| [15 · Stale reference](15-stale-reference/README.md) | [reference.c](15-stale-reference/src/reference.c) | [test_reference.c](15-stale-reference/tests/test_reference.c) |
| [26 · Signed current](26-shunt-current/README.md) | [shunt.c](26-shunt-current/src/shunt.c) | [test_shunt.c](26-shunt-current/tests/test_shunt.c) |
| [33 · Conduction paths](33-back-to-back-mosfets/README.md) | [paths.c](33-back-to-back-mosfets/src/paths.c) | [test_paths.c](33-back-to-back-mosfets/tests/test_paths.c) |

Run [check-c.sh](check-c.sh) from the repository root with a Unix shell, `mktemp` and a C11 compiler (`cc` or set `CC`). No Python or device SDK is needed. Each lab builds separately. The script checks exit codes for the normal example (0), injected fault (1) and tests (0), then removes the temporary binaries.

~~~sh
sh check-c.sh
~~~

저장소 최상위 폴더에서 위 명령을 실행한다. 각 편의 정상 예제는 0, 결함 예제는 1, 테스트는 0으로 종료해야 한다. 의도적으로 실패하는 예제의 출력도 보인다. 마지막에 `All 34 C11 labs passed.`가 나오면 전체 검사가 끝난다.

Each lab guide describes the synthetic cases compared with Python. These checks cover selected decisions and numeric results. The script runs C alone. In [Part 07](07-measurement-calibration/README.md), C converts each floating field to text and back, while Python uses JSON. Their failure messages can appear in a different order and on different output streams.

The exercises assume a host with 8-bit bytes, exact-width integer types and IEEE binary32 and binary64 arithmetic. [Part 20](20-c28x-octets/README.md) models the 16-bit C28x byte explicitly. Host tests cannot establish target ABI compatibility, interrupt timing or hardware behavior.

편별 안내에서 Python과 대조한 합성 입력과 판정 범위를 확인할 수 있다. 위 스크립트는 C만 실행한다. 07편은 C에서 실수 필드별로 문자열 변환과 복원을 시험하고 Python에서 JSON을 사용한다. 두 구현은 오류를 출력하는 시점과 스트림도 다르다. PC의 8비트 바이트와 C28x의 16비트 바이트 차이는 20편에서 다룬다. 실제 타깃의 ABI와 실행 시간, 하드웨어 동작은 별도 검증이 필요하다.

### Python reference · Python 기준 계산

Use Python 3.9 or later and its standard library. From this repository’s root, run the commands one at a time. First keep the rewrite policy and compare the clean input with the one that adds a delayed write. Then keep the delayed write and switch to the snapshot policy. The [Part 15 lab](15-stale-reference/README.md) gives the full output and assumptions.

Python 3.9 이상과 표준 라이브러리만 사용한다. 저장소 최상위 폴더에서 아래 명령을 한 줄씩 실행한다. 먼저 재대입 방식을 유지한 채 정상 입력과 늦은 쓰기를 추가한 입력을 비교한다. 그다음 늦은 쓰기는 그대로 두고 묶음 교체 방식으로 바꾼다. 전체 출력과 전제는 [15편 실습](15-stale-reference/README.md)에 있다.

~~~sh
cd 15-stale-reference
python3 -B -m unittest discover -s tests -v
python3 -B src/reference.py fixtures/clean.csv rewrite
python3 -B src/reference.py fixtures/late.csv rewrite
python3 -B src/reference.py fixtures/late.csv snapshot
~~~

| Run / 실행 | Exit / 종료 코드 | Expected result / 예상 결과 |
| --- | --- | --- |
| Unit tests / 단위 테스트 | 0 | `OK` |
| Clean / 정상 | 0 | `PASS both ticks agree` |
| Late write, rewrite / 늦은 쓰기와 재대입 | 1 | `FAIL t=6 read saw A/REST/0` |
| Late write, snapshot / 늦은 쓰기와 묶음 교체 | 0 | `PASS both ticks agree` |

The failure at virtual time 6 is intentional. Read the fields as step, mode and target. The first calculation reads `A/REST/0` where it should see `B/CC/6`. In the next run both ticks pass because each read and each modeled load matches the requested tuple. In any lab folder, use the same unit test command and the input examples in its README. On Windows, use `py -3` in place of `python3` if that launcher selects a compatible interpreter. The examples use local files only. No board, firmware installation or power source is required.

가상 시각 6의 실패는 의도한 결과다. 표식은 단계, 모드, 목표 순서다. 첫 연산이 `B/CC/6`을 읽어야 할 때 `A/REST/0`을 읽었다. 다음 실행에서는 두 틱 모두 읽은 값과 모의 반영값이 각각 요청한 묶음과 일치해 통과한다. 다른 편에서도 해당 폴더로 이동한 뒤 같은 단위 테스트 명령과 그 편의 README에 있는 입력 예시를 쓴다. Windows에서 `py -3`이 해당 버전의 파이썬을 실행한다면 `python3` 대신 쓸 수 있다. 실습은 로컬 파일만 사용하며 보드와 펌웨어 설치, 전원 인가가 필요 없다.

## All articles · 전체 목차

The guide in 00 includes the diagrams. Parts 01–34 each have a lab. The decision records and lab instructions are in English.

00편은 흐름도를 담은 길잡이다. 01–34편에는 각각 실습이 있다. 설계 결정 기록과 실습 안내는 영어로 제공한다.

| Part | English | 한국어 | Decision | Guide / Lab | Cover |
| --- | --- | --- | --- | --- | --- |
| 00 | [Digital Power Control on the TMS320F28377D](00-overview/ARTICLE.md) | [TMS320F28377D로 읽는 디지털 전력 제어](00-overview/ARTICLE.ko.md) | [ADR 00](00-overview/ADR.md) | [Guide 00](00-overview/README.md) | [PNG 00](00-overview/cover.png) |
| 01 | [What Does a Buck Converter Actually Control?](01-buck-basics/ARTICLE.md) | [벅 컨버터에서 듀티로 제어하는 것은 무엇일까?](01-buck-basics/ARTICLE.ko.md) | [ADR 01](01-buck-basics/ADR.md) | [Lab 01](01-buck-basics/README.md) | [PNG 01](01-buck-basics/cover.png) |
| 02 | [When Does a Sample Reach the PWM?](02-sample-to-pwm/ARTICLE.md) | [표본은 언제 PWM에 반영될까?](02-sample-to-pwm/ARTICLE.ko.md) | [ADR 02](02-sample-to-pwm/ADR.md) | [Lab 02](02-sample-to-pwm/README.md) | [PNG 02](02-sample-to-pwm/cover.png) |
| 03 | [Can a Positive Voltage Difference Discharge a Battery?](03-differential-output/ARTICLE.md) | [두 출력의 전압차가 양수여도 배터리가 방전될까?](03-differential-output/ARTICLE.ko.md) | [ADR 03](03-differential-output/ADR.md) | [Lab 03](03-differential-output/README.md) | [PNG 03](03-differential-output/cover.png) |
| 04 | [Which Core Can Start the Loop?](04-dual-core-startup/ARTICLE.md) | [어느 코어가 제어 루프를 시작할 수 있을까?](04-dual-core-startup/ARTICLE.ko.md) | [ADR 04](04-dual-core-startup/ADR.md) | [Lab 04](04-dual-core-startup/README.md) | [PNG 04](04-dual-core-startup/cover.png) |
| 05 | [How Often Does Each Channel Run?](05-control-ticks/ARTICLE.md) | [채널마다 제어 연산은 얼마 간격으로 실행될까?](05-control-ticks/ARTICLE.ko.md) | [ADR 05](05-control-ticks/ADR.md) | [Lab 05](05-control-ticks/README.md) | [PNG 05](05-control-ticks/cover.png) |
| 06 | [Did the CLA Collect a Matching Pair?](06-cla-sample-pair/ARTICLE.md) | [CLA가 가져온 전압과 전류는 한 쌍일까?](06-cla-sample-pair/ARTICLE.ko.md) | [ADR 06](06-cla-sample-pair/ADR.md) | [Lab 06](06-cla-sample-pair/README.md) | [PNG 06](06-cla-sample-pair/cover.png) |
| 07 | [What Makes an ADC Code a Measurement?](07-measurement-calibration/ARTICLE.md) | [ADC 코드는 언제 측정값이 될까?](07-measurement-calibration/ARTICLE.ko.md) | [ADR 07](07-measurement-calibration/ADR.md) | [Lab 07](07-measurement-calibration/README.md) | [PNG 07](07-measurement-calibration/cover.png) |
| 08 | [Which Filter Did the Controller Read?](08-filter-delay/ARTICLE.md) | [제어기가 읽은 값은 어느 필터의 출력일까?](08-filter-delay/ARTICLE.ko.md) | [ADR 08](08-filter-delay/ADR.md) | [Lab 08](08-filter-delay/README.md) | [PNG 08](08-filter-delay/cover.png) |
| 09 | [Where Does the Proportional Term Act?](09-current-loop/ARTICLE.md) | [비례항은 어디에 작용할까?](09-current-loop/ARTICLE.ko.md) | [ADR 09](09-current-loop/ADR.md) | [Lab 09](09-current-loop/README.md) | [PNG 09](09-current-loop/cover.png) |
| 10 | [Who Owns the Current Reference in CV Mode?](10-cc-cv-transition/ARTICLE.md) | [정전압 모드에서는 누가 전류 지령을 정할까?](10-cc-cv-transition/ARTICLE.ko.md) | [ADR 10](10-cc-cv-transition/ADR.md) | [Lab 10](10-cc-cv-transition/README.md) | [PNG 10](10-cc-cv-transition/cover.png) |
| 11 | [Which PWM Cycle Gets the New Duty?](11-pwm-update/ARTICLE.md) | [새 듀티는 어느 PWM 주기에 반영될까?](11-pwm-update/ARTICLE.ko.md) | [ADR 11](11-pwm-update/ADR.md) | [Lab 11](11-pwm-update/README.md) | [PNG 11](11-pwm-update/cover.png) |
| 12 | [How Many Current Loops Are Running?](12-channel-sharing/ARTICLE.md) | [전류 제어 루프는 몇 개가 돌고 있을까?](12-channel-sharing/ARTICLE.ko.md) | [ADR 12](12-channel-sharing/ADR.md) | [Lab 12](12-channel-sharing/README.md) | [PNG 12](12-channel-sharing/cover.png) |
| 13 | [What Does a Command Acknowledgment Mean?](13-host-command/ARTICLE.md) | [명령에 응답했다면 어디까지 처리한 걸까?](13-host-command/ARTICLE.ko.md) | [ADR 13](13-host-command/ADR.md) | [Lab 13](13-host-command/README.md) | [PNG 13](13-host-command/cover.png) |
| 14 | [When Is an IPC Buffer Free?](14-ipc-ownership/ARTICLE.md) | [IPC 버퍼는 언제 다시 써도 될까?](14-ipc-ownership/ARTICLE.ko.md) | [ADR 14](14-ipc-ownership/ADR.md) | [Lab 14](14-ipc-ownership/README.md) | [PNG 14](14-ipc-ownership/cover.png) |
| 15 | [Why Did the Previous Current Reference Survive?](15-stale-reference/ARTICLE.md) | [새 명령을 받았는데 왜 이전 전류 기준이 남았을까?](15-stale-reference/ARTICLE.ko.md) | [ADR 15](15-stale-reference/ADR.md) | [Lab 15](15-stale-reference/README.md) | [PNG 15](15-stale-reference/cover.png) |
| 16 | [Can Telemetry Prove Current Tracking?](16-telemetry/ARTICLE.md) | [원격 계측값만으로 전류 지령 추종을 입증할 수 있을까?](16-telemetry/ARTICLE.ko.md) | [ADR 16](16-telemetry/ADR.md) | [Lab 16](16-telemetry/README.md) | [PNG 16](16-telemetry/cover.png) |
| 17 | [What Actually Stopped the Output?](17-fault-response/ARTICLE.md) | [출력을 멈춘 것은 무엇이었을까?](17-fault-response/ARTICLE.ko.md) | [ADR 17](17-fault-response/ADR.md) | [Lab 17](17-fault-response/README.md) | [PNG 17](17-fault-response/cover.png) |
| 18 | [Can You Reconstruct One Control Cycle?](18-cycle-reconstruction/ARTICLE.md) | [제어 한 주기를 복원할 수 있을까?](18-cycle-reconstruction/ARTICLE.ko.md) | [ADR 18](18-cycle-reconstruction/ADR.md) | [Lab 18](18-cycle-reconstruction/README.md) | [PNG 18](18-cycle-reconstruction/cover.png) |
| 19 | [Why Didn’t the Same Project Build on F28388D?](19-coff-to-eabi/ARTICLE.md) | [F28388D로 옮기자 왜 같은 프로젝트가 빌드되지 않았을까?](19-coff-to-eabi/ARTICLE.ko.md) | [ADR 19](19-coff-to-eabi/ADR.md) | [Lab 19](19-coff-to-eabi/README.md) | [PNG 19](19-coff-to-eabi/cover.png) |
| 20 | [How Many Octets Are in a C28x Byte?](20-c28x-octets/ARTICLE.md) | [C28x의 한 바이트에는 옥텟이 몇 개 들어갈까?](20-c28x-octets/ARTICLE.ko.md) | [ADR 20](20-c28x-octets/ADR.md) | [Lab 20](20-c28x-octets/README.md) | [PNG 20](20-c28x-octets/cover.png) |
| 21 | [Which Processor Owns the Peripheral After Migration?](21-peripheral-ownership/ARTICLE.md) | [이관한 뒤에는 어느 프로세서가 주변장치를 맡을까?](21-peripheral-ownership/ARTICLE.ko.md) | [ADR 21](21-peripheral-ownership/ADR.md) | [Lab 21](21-peripheral-ownership/README.md) | [PNG 21](21-peripheral-ownership/cover.png) |
| 22 | [When Has an Ethernet Update Really Arrived?](22-ethernet-update/ARTICLE.md) | [이더넷으로 받은 업데이트는 언제 수신이 끝났다고 할 수 있을까?](22-ethernet-update/ARTICLE.ko.md) | [ADR 22](22-ethernet-update/ADR.md) | [Lab 22](22-ethernet-update/README.md) | [PNG 22](22-ethernet-update/cover.png) |
| 23 | [What Actually Ran From RAM?](23-load-and-run/ARTICLE.md) | [실제로 RAM에서 실행된 코드는 어디까지였을까?](23-load-and-run/ARTICLE.ko.md) | [ADR 23](23-load-and-run/ADR.md) | [Lab 23](23-load-and-run/README.md) | [PNG 23](23-load-and-run/cover.png) |
| 24 | [Can Flash Be Updated While Code Is Running?](24-flash-execution/ARTICLE.md) | [코드를 실행하면서 플래시를 갱신할 수 있을까?](24-flash-execution/ARTICLE.ko.md) | [ADR 24](24-flash-execution/ADR.md) | [Lab 24](24-flash-execution/README.md) | [PNG 24](24-flash-execution/cover.png) |
| 25 | [Which Firmware Pair Can Boot After an Interruption?](25-dual-core-recovery/ARTICLE.md) | [업데이트가 중단되면 어느 펌웨어 쌍으로 부팅할까?](25-dual-core-recovery/ARTICLE.ko.md) | [ADR 25](25-dual-core-recovery/ADR.md) | [Lab 25](25-dual-core-recovery/README.md) | [PNG 25](25-dual-core-recovery/cover.png) |
| 26 | [How Does a Shunt Become a Signed Current?](26-shunt-current/ARTICLE.md) | [션트 양단의 전압은 어떻게 부호 있는 전류가 될까?](26-shunt-current/ARTICLE.ko.md) | [ADR 26](26-shunt-current/ADR.md) | [Lab 26](26-shunt-current/README.md) | [PNG 26](26-shunt-current/cover.png) |
| 27 | [Which Voltage Does the CV Loop See?](27-voltage-sensing/ARTICLE.md) | [정전압 루프는 어느 지점의 전압을 볼까?](27-voltage-sensing/ARTICLE.ko.md) | [ADR 27](27-voltage-sensing/ADR.md) | [Lab 27](27-voltage-sensing/README.md) | [PNG 27](27-voltage-sensing/cover.png) |
| 28 | [Where Are the Eighteen Bits?](28-sar-decoding/ARTICLE.md) | [외장 SAR ADC의 18비트는 어디에 들어 있을까?](28-sar-decoding/ARTICLE.ko.md) | [ADR 28](28-sar-decoding/ADR.md) | [Lab 28](28-sar-decoding/README.md) | [PNG 28](28-sar-decoding/cover.png) |
| 29 | [Did the Analog Input Settle in Time?](29-settling-error/ARTICLE.md) | [표본을 잡기 전에 아날로그 입력은 충분히 안정됐을까?](29-settling-error/ARTICLE.ko.md) | [ADR 29](29-settling-error/ADR.md) | [Lab 29](29-settling-error/README.md) | [PNG 29](29-settling-error/cover.png) |
| 30 | [Did the Math Accelerator Meet the Deadline?](30-math-accelerators/ARTICLE.md) | [수학 가속기를 쓰면 제시간에 계산을 끝낼 수 있을까?](30-math-accelerators/ARTICLE.ko.md) | [ADR 30](30-math-accelerators/ADR.md) | [Lab 30](30-math-accelerators/README.md) | [PNG 30](30-math-accelerators/cover.png) |
| 31 | [Can a Trip Reach the PWM Without an ISR?](31-hardware-trip/ARTICLE.md) | [인터럽트 처리 루틴을 거치지 않고 PWM을 차단할 수 있을까?](31-hardware-trip/ARTICLE.ko.md) | [ADR 31](31-hardware-trip/ADR.md) | [Lab 31](31-hardware-trip/README.md) | [PNG 31](31-hardware-trip/cover.png) |
| 32 | [What Did the Debugger Really Show?](32-real-time-debug/ARTICLE.md) | [디버거 화면의 값은 언제 읽은 것일까?](32-real-time-debug/ARTICLE.ko.md) | [ADR 32](32-real-time-debug/ADR.md) | [Lab 32](32-real-time-debug/README.md) | [PNG 32](32-real-time-debug/cover.png) |
| 33 | [Why Can Current Still Flow With PWM Off?](33-back-to-back-mosfets/ARTICLE.md) | [PWM을 껐는데도 전류가 흐를 수 있는 이유는?](33-back-to-back-mosfets/ARTICLE.ko.md) | [ADR 33](33-back-to-back-mosfets/ADR.md) | [Lab 33](33-back-to-back-mosfets/README.md) | [PNG 33](33-back-to-back-mosfets/cover.png) |
| 34 | [What Can a Damaged Power Stage Tell Us?](34-failure-analysis/ARTICLE.md) | [파손된 전력단에서 어디까지 알 수 있을까?](34-failure-analysis/ARTICLE.ko.md) | [ADR 34](34-failure-analysis/ADR.md) | [Lab 34](34-failure-analysis/README.md) | [PNG 34](34-failure-analysis/cover.png) |
