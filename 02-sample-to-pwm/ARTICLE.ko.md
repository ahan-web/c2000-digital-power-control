# 표본은 언제 PWM에 반영될까?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![가상 시간축에서 읽기 여유와 쓰기 마감을 비교한 그림](cover.png)

*새 결과를 읽을 수 있는 시각보다 두 틱 먼저 읽어 봤다. PWM 갱신 여유는 오히려 늘었다.*

이번 실습에서 쓰기 여유가 가장 넉넉한 결과를 나는 맨 먼저 버린다. PWM이 비교값을 옮기기까지 여덟 틱이나 남았지만, 새 값이 준비되기 두 틱 전에 이미 읽어 버렸다. 잘못된 입력으로 계산해도 마감은 지킬 수 있다.

인터럽트 진입은 시간을 재기 편한 출발점이다. 하지만 알고 싶은 구간은 대개 그보다 길다. 핸들러가 시작하기 전에 이미 아날로그 입력을 받아들였고, 핸들러에서 돌아온 뒤에도 출력은 한동안 그대로일 수 있다.

[01편](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/01-buck-basics)에서는 듀티 요청이 이상적인 벅 출력에 어떤 영향을 주는지 따졌다. 이번에는 그 요청과 표본 하나를 연결해 본다. 아래의 틱은 전부 하나의 가상 시계로 센 값이다. 특정 소자의 마이크로초로 환산할 근거는 없다.

## 첫 시각은 요청을 보낸 때다

ADC의 전압 채널을 예로 들자. PWM 카운터가 비교값에 도달해 변환 시작 요청(SOC)을 보낸다. 해당 변환에 사용할 채널과 획득 구간도 설정돼 있어야 한다. 요청이 들어올 때 ADC가 이미 바쁠 수도 있다. 요청 시각 하나만으로 입력 추적이 언제 끝났는지는 알 수 없다.

획득 구간 동안 샘플링 회로는 입력 전압에 가까워질 시간을 얻는다. 구간이 끝나면 그때 붙잡아 둔 값을 바탕으로 변환한다. 디지털 결과가 만들어져 레지스터에 저장되기까지는 시간이 더 필요하다. 변환 도중 입력이 변하면 방금 갱신된 레지스터에도 그보다 앞선 아날로그 상태가 담긴다.

실습에서는 획득 종료를 표본 시각으로 삼았다. 표본의 나이를 같은 기준으로 계산하기 위해서다. 샘플링 순간의 불확실성, 전단 회로의 정착과 아날로그 필터 지연은 제외했다. 샘플링 커패시터에 이미 오차가 생겼다면 인터럽트 일정을 정확히 지켜도 그대로 전달된다.

F2837xD의 [기술 참조 매뉴얼](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf)에서는 11.3절과 11.7절, 11.12절을 함께 읽는 편이 좋다. 트리거와 획득 설정을 짚고 인터럽트 펄스 위치와 결과가 저장되는 시점을 비교한다. 펄스를 일찍 내면 프로세서가 미리 일을 시작할 수 있다. 반면 이전 값이 남아 있을 때 읽어도 숫자가 그럴듯할 수 있다. 연속 표본 사이에 입력이 거의 변하지 않을 때 특히 그렇다.

## TI 예제는 미리 얻은 시간을 어디에 쓸까?

다른 C2000 계열에 구체적인 예가 있다. F28004x용 DigitalPower SDK의 [buck_hal.c](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/f28004x/drivers/source/buck_hal.c)에서 ADC 트리거 설정을 따라가면 상향 계수 중 CMPB 일치가 SOCA를 만든다. 전압 결과에 대한 인터럽트 소스는 따로 고른다. 펄스 위치를 정하는 기호를 [buck_user_settings.h의 156행](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/f28004x/buck/buck_user_settings.h)까지 따라가면 획득 구간 종료로 풀린다.

이제 [buck_main.c](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/f28004x/buck/buck_main.c)에서 CPU 경로를 따라 [buck.h](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/source/buck/include/buck.h)의 `BUCK_runIsr`로 들어가 보자. 진입 때 카운터를 기록하는 부분과 전압을 읽는 부분이 떨어져 있다. 하드웨어가 펄스를 낸 뒤 결과를 처음 읽기까지 인터럽트 지연, 진입 명령, 결과와 무관한 연산이 끼어들 수 있다. 소스에서 조사할 위치는 알 수 있다. 그 간격의 하한을 구하려면 선택한 빌드와 실제 명령 경로, 클럭 사이의 관계까지 필요하다.

그래서 조기 인터럽트 설정을 보고 곧바로 이전 값을 읽었다고 결론 내리지 않는다. 반대로 읽기 전에 C 코드가 몇 줄 있다는 이유로 필요한 시간만큼 지연된다고 보기도 어렵다. 새 결과를 읽는지 보려면 읽기까지 가장 짧은 경로를 따져야 한다. 쓰기 마감에는 가장 긴 경로가 문제다. 진입부를 최적화해 일을 조금 줄이면 한쪽에는 유리하고 다른 쪽에는 불리할 수 있다.

## 두 번째 기준 시각은 하드웨어가 정한다

PWM 비교 레지스터에는 정해진 전송 이벤트를 기다리는 섀도 값이 있을 수 있다. 이 방식에서는 소프트웨어가 쓰기를 마쳐도 현재 주기에는 기존 활성값을 계속 쓴다. 전송이 일어나야 새 값으로 비교할 수 있고, 카운터가 일치해 설정된 출력 동작이 일어나는 시점은 더 뒤일 수 있다.

같은 TI 예제의 동기 벅 설정은 주기 끝에 CMPA를 옮긴다. 전압 모드에서는 영점과 상향 계수 중 CMPA 일치 때의 출력 동작을 함께 봐야 비교값의 뜻이 드러난다. 루프 헤더에서 `BUCK_logDutyUpdateMargin`을 따라가 보면 왜 남은 여유의 최솟값을 보는지 이해할 수 있다. 평균이 넉넉해도 경계에 늦은 갱신 한 번을 놓칠 수 있다.

이 시리즈의 배경인 두 출력 응용에서는 정적 설정상 영점에서 섀도 값을 옮긴다. 타이머가 제어 경로를 구동하고 따로 수집한 결과를 사용한다. 어느 경계를 지켜야 하느냐는 질문은 가져오되 답은 다시 찾아야 한다. TI 예제의 트리거와 반영 위치를 그대로 대입하면 다른 시스템의 시간표를 그리게 된다.

TI의 [디지털 전력 제어 강의 21장](https://www.ti.com/lit/ml/sprb211/sprb211.pdf)도 비교해 볼 만하다. PWM 재반영 전에 변환과 계산 시간을 배정하고 PWM 지연도 넣어 설계한 예다. 보상기 입장에서 표본 시점이 중요한 이유를 설명하는 가정이다. 어느 쪽 코드의 실측값으로도 쓸 수 없다.

## 섞인 행을 시간순으로 복원하기

입력 파일의 행을 일부러 뒤섞었다. 검사기는 사건 이름으로 시각을 찾고 앞뒤 관계가 가능한지 확인한다. 정상 입력을 가상 시계 순서로 정렬한 결과는 다음과 같다.

```text
tick     4      8     10     14     15     24     30     36
event  trigger hold  entry  ready  read  write   load   edge
```

10틱에 핸들러가 시작할 때는 아직 변환 중이다. 14틱부터 결과를 읽을 수 있다. 처음 실제로 읽는 15틱에 표본은 획득이 끝난 8틱부터 따져 일곱 틱 묵었다. 반면 준비 시각을 기준으로 읽기 여유는 한 틱뿐이다. 둘 다 같은 읽기 명령을 기준으로 계산하지만 표본의 나이와 읽기 여유가 답하는 질문은 다르다.

쓰기는 24틱에 도착해 30틱의 반영까지 여섯 틱이 남는다. 획득 종료부터 반영까지는 22틱, 출력 변화 후보인 36틱까지는 28틱이다. 지연이 얼마냐는 질문을 받으면 다음 계산에 어느 끝점을 쓸지 먼저 확인하고 싶다. 여기서 에지는 출력이 바뀔 수 있는 시점으로 넣었다. 듀티 파형이나 출력 강제 설정, 트랜지스터까지 모델링해 실제 변화를 확인한 것은 아니다.

두 판정식의 등호는 일부러 다르게 정했다. 준비 시각은 읽기가 허용되는 첫 틱이므로 그때 읽어도 통과한다. 쓰기는 목표 반영 시각보다 엄격하게 앞서야 한다. 같은 틱이면 이 규칙에서 확보한 여유가 없다. 실제 주변장치가 같은 사이클의 요청을 어떤 순서로 처리하는지는 별도 문제다.

## 서로 다른 두 실패를 고쳐 보기

조기 읽기 파일에서는 읽기를 12틱, 쓰기를 22틱으로 옮겼다. `read-ready=-2 load-write=+8 ticks`에 이어 `FAIL early read`가 나온다. 반영 시각을 뒤로 밀면 쓰기 여유만 더 늘고 읽기 문제는 남는다. 일찍 진입해서 결과에 의존하지 않는 일을 먼저 하고 유효성이 확보된 뒤 읽는 방법을 생각할 수 있다.

마감 실패 파일에서는 15틱의 유효한 읽기를 유지하고 30틱에 쓴다. `read-ready=+1 load-write=+0 ticks`와 `FAIL missed deadline`이 나온다. 동률에서 반영이 먼저 출력되는 것은 파일의 행 순서 때문이다. 판정은 시각을 직접 비교하므로 두 행을 뒤집어도 실패한다.

복사본에서 쓰기만 29틱으로 옮기면 한 틱을 남기고 통과한다. 이번에는 읽기를 12틱으로 당기고 쓰기를 31틱까지 밀어 보자. 두 문제가 함께 나와야 한다. 첫 번째 음수만 보고 멈추면 다음 디버깅에서 두 번째 문제를 다시 찾아야 한다.

주기적으로 실행하는 시스템에서 반영을 놓치면 이전 비교값이 계속 활성 상태일 수 있다. 다음 쓰기가 대기 중인 값을 덮어 끝내 적용되지 않을 수도 있다. 정확히 한 주기가 더 걸렸다고 하려면 이후의 반영과 쓰기까지 알아야 한다. [11편](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/11-pwm-update)에서 이 문제로 돌아온다.

지금은 시간에 관한 주장 옆에 네 가지를 적어 두자. 어떤 표본을 잡았고, 언제부터 읽을 수 있었으며, 어느 쓰기에 쓰였고, 어떤 하드웨어 이벤트에서 그 값을 받을 수 있었는가? [03편](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output)부터는 레그가 하나 더 생긴다. 두 쓰기가 모두 제때 끝나더라도 물리적인 부호 기준은 여전히 필요하다.

[실습 안내](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm) · [모델](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm/src/timeline.py) · [합성 입력](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm/fixtures) · [단위 테스트](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm/tests/test_timeline.py) · [설계 결정](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm/ADR.md)

## 소스 코드 및 테스트

- [C11 구현](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/02-sample-to-pwm/src/timeline.c)
- [C11 단위 테스트](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/02-sample-to-pwm/tests/test_timeline.c)
- [Python 참조 구현](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/02-sample-to-pwm/src/timeline.py)
- [빌드 및 실행 방법](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/02-sample-to-pwm/README.md)
