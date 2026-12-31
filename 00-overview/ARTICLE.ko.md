# TMS320F28377D로 읽는 디지털 전력 제어

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![제어와 명령, 정지 경로를 따라가는 세 가지 흐름](cover.png)

*호스트에서 새 전류 지령을 보냈고 접수 응답도 받았다. 그런데 다음 제어 연산에는 예전 값이 들어갔다. 어디에 첫 시각을 기록할까?*

나는 제어기가 기준값을 읽는 자리에 먼저 시각을 적겠다. 거기서 양방향으로 따라간다. 앞쪽에서는 어떤 요청이 이 값을 공급하기로 했는지, 뒤쪽에서는 어느 PWM 주기부터 이 계산을 쓸 수 있었는지 묻는다. 전류 표시 화면부터 보면 두 질문이 모두 어려워진다. 화면 속 숫자는 이미 필터와 보고 주기를 거쳐 다른 프로세서까지 다녀왔을 수 있다.

이 질문을 중심으로 본편 34편을 엮었다. C 함수 호출과 인터럽트를 따라갈 수 있고 전력전자는 처음일 수도 있는 펌웨어 개발자를 염두에 뒀다. 앞의 18편은 제어 시스템 하나를 따라간다. 뒤의 16편은 바이너리 인터페이스부터 아날로그 입력과 고장 근거의 한계까지 그 아래 깔린 전제를 다시 살핀다. 이 글은 그 길잡이다.

## 설명이 잘 안 되는 관찰에서 시작한다

대표작인 [15편](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/15-stale-reference)의 주제는 전환 뒤에도 남은 이전 기준값이다. 당시 기록에는 여러 지점의 값을 비교하고 전환을 반복하면서 중간 단계의 값이 남는 경우를 좁혀 간 흔적이 있다. 정적 검토에서도 목표값이 다르면 다시 쓰는 조건문을 볼 수 있었다. 이들을 하나의 검증된 변경 이력으로 연결하거나 현장의 문제가 해결됐다고 말할 근거는 없다.

그 빈틈을 합성 실습의 질문으로 바꿨다. 같은 명령을 가리키는 기록이 세 개 있다고 하자. 호스트는 응답을 받았다. 상대 프로세서도 수신을 확인했다. 다음으로 제어 연산이 가능한 틱에는 여전히 이전 기준값이 쓰였다. 셋 다 정확한 기록일 수 있다. 새 요청이 어디까지 전달됐고 어느 지점부터 그 요청임을 식별할 수 없는지 찾는 편이 유용하다.

네트워크가 먼저 의심된다면 13편과 14편을 먼저 보자. 램프 구간이라 제어기가 예전 값을 유지해야 했다고 생각한다면 09편과 10편부터 읽어 보자. 그다음 15편으로 돌아온다. 요청한 목표와 이번 연산에서 채택한 기준을 구별하는 자리에서 두 경로가 만난다.

## 전력단 그림은 연필로 그린다

기억에 따르면 상위 인버터 쪽에서 전원을 받아 두 벅 출력이 배터리 양쪽 단자를 각각 맡았다. 정적으로 확인한 코드에서는 논리 채널마다 PWM 모듈을 한 쌍씩 쓰고 한 레그는 기준 듀티에 두면서 다른 레그에는 제한된 변화량을 더했다. 충전과 방전의 전류 지령에는 다른 부호가 붙었다. 채널끼리 일을 나누는 별도 경로도 있었다. 단자 배선, 절연 여부, 전력이 계통으로 돌아가는 경로는 이 단서만으로 확인할 수 없다.

실습에서는 버스와 기준점을 공유하는 이상적인 평균 전압원 두 개를 둔다. 그 사이에 인덕턴스 L과 저항 R, 배터리 기전력 E를 직렬로 놓고 양방향 전류를 허용한다. 배터리 양극으로 들어가는 전류가 양수다. 양극 쪽을 A, 음극 쪽을 B라 하면 `vΔ ≈ (dA − dB) × Vbus`, `L × di/dt = vΔ − E − R × i`가 된다.

[03편](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output)의 가상 정상상태 두 개에서는 똑같은 양의 전압차 4 V에서 각각 +0.5 A와 −0.5 A가 나온다. 전압차의 부호를 뒤집지 않고도 전류 방향이 달라진다. 지금 흐르는 전류 방향과 그 기울기도 구분해야 한다. 나중에 정지 요청을 다룰 때 다시 필요한 구분이다.

## 표본 하나를 따라간다

아래 그림들은 정적 검토에서 읽은 역할을 간추린 것이다. 화살표는 의존 관계와 요청을 나타낸다. 간격은 동기화된 실행 기록에서 얻은 시간이 아니다. 저장된 링크 맵과 그보다 수정 시각이 늦은 소스 파일만으로는 어떤 내용이 함께 실행됐는지 확정하기 어렵다.

```text
CPU1 타이머
  ├─ 다음 채널 요청 → 외부 변환
  │     → 완료 인터럽트를 거쳐 CLA 작업 교대
  │     → 전압과 전류를 채널별로 저장
  └─ 현재 채널 저장값과 앞선 버스 전압 결과 읽기
        → 보정 → 필터 → 전류 검사
        → 허용 시 기준 선택 → 연산
        → 두 비교값 기록 → 유효한 영점 반영
        → 출력 동작과 데드밴드
```

다음 채널의 수집이 진행되는 동안 현재 채널을 읽는 쪽을 보자. 타이머는 다른 채널의 변환을 요청하고 지금 처리할 채널에는 앞서 저장해 둔 결과를 쓸 수 있다. 제어 연산 가속기(CLA)가 수집 작업을 나눠 맡는다. 한 작업이 끝나면 다른 작업을 요청할 수 있다. 메모리에 나란히 놓인 그럴듯한 값 두 개도 서로 다른 시각에 얻었을 수 있다.

버스 전압에도 별도의 이력이 있다. 내부 ADC에서 이미 나온 결과를 계산에 쓰면서 다음 변환을 요청할 수 있다. 이후의 피드백 값은 보정과 필터 선택에 따라 달라진다. 응답이 늦다고 보상기부터 의심하기 전에 연산 시점의 채널, 표본 나이와 선택한 필터부터 확인하고 싶다.

## 나가는 명령과 돌아오는 보고를 따라간다

```text
호스트 요청 → CPU2 검사 → 호스트 응답
  └─ 접수 시 → 단계 정보 또는 이벤트 → CPU2 운전 상태
        └─ 메시지 RAM과 플래그로 지령 전달 → CPU1 수신
              ├─ IPC 확인 응답
              └─ 절차 → 준비 상태와 모드를 CPU2에 통지
                    └─ 기준 → 제어 틱 → 주기별 피드백 보고
                          → CPU2 누산 → 전송 → 호스트 표시
```

단계 정보가 먼저 도착하고 나중에 그 단계를 선택하는 이벤트가 올 수 있다. 준비 통지에 따라 CPU2가 다음에 보낼 내용도 달라진다. CPU1에서는 절차에 따라 대기나 램프를 거친 뒤 기준을 쓸 수 있다. 그림에서 호스트 응답과 프로세서 간 통신(IPC)의 확인 응답을 따로 끝낸 이유다.

돌아오는 경로에서는 제어 연산 중 일부만 골라 보고할 수 있다. CPU2가 전송 전에 여러 값을 누산할 수도 있다. 호스트 화면은 이상을 알아차리기 좋은 곳이지만 특정 표본 하나를 지목하기는 어렵다. 펌웨어에서 확인할 수 있는 것은 전송을 위해 준비하는 내용까지다. 화면 표시 방식을 모두 복원할 호스트 구현은 확보하지 못했다.

## 정지 요청을 끝까지 따라가면 모르는 것이 남는다

```text
필터 전류 → 조건 검사 → 고장 표시 → 정지 요청
    → 오류와 당시 값을 CPU2에 보고
CPU2 감시 또는 오류 수신 → 오류 상태
    → 고장 지령 → CPU1 절차
    → 영전류 지령·대기·해제 → 게이트 상태?  전류?

정상 단계 종료 → 사유 → 다음 단계 또는 종료
독립 트립 → 연결 경로?  출력 상태?  남은 전류 경로?
```

소프트웨어 검사는 모드와 허용 상태, 예외 조건에 따라 달라질 수 있다. 고장 보고가 두 프로세서 사이를 오가는 동안 다른 처리는 아직 진행 중일 수 있다. 정상 단계 종료는 사유가 다르고, 고장 때 막아야 하는 전환을 허용할 수도 있다. 처음 어긋난 조건과 나중에 호스트에 표시된 상태는 따로 기록하겠다.

영전류 기준은 제어기에 무엇을 요청했는지 알려 준다. 독립적인 하드웨어 트립을 주장하려면 신호 연결과 설정, 전기적 경로에 관한 별도 근거가 필요하다. PWM 상태를 알더라도 다른 길로 전류가 흐르는지는 여전히 남는다. 마지막 두 편에서 양쪽 극성과 파손 부품이 남긴 근거를 살피는 이유다. 파손을 재현하거나 확인되지 않은 원인을 지목하지 않는다.

## 관심사에 따라 길을 고른다

처음부터 읽는다면 01–12편을 읽고 13–18편에서 명령과 응답을 복원해 보자. MCU가 익숙하다면 06편을 먼저 보고 기동을 다루는 04편으로 돌아와도 좋다. 시스템에 관심이 있다면 16편에서 표시값을 거슬러 올라가 보자. 이관과 유지보수는 두 이미지를 계속 구분하면서 19–25편을 차례로 읽는다.

또 하나 권하고 싶은 출발점은 26편이다. 나는 계측 회로와 DSP 입력을 모두 맡았다. 26–29편에서는 션트 양단의 전압이 제어 루프에서 쓰는 수치가 되기까지의 판단을 따라간다. 06–10편과 20편을 함께 보면 좋다. 예제의 부품과 수치는 가상으로 정했다. 18비트 실습은 코드 복원을 위한 예이며 특정 빌드에서 그 형식을 선택했다는 주장은 아니다. 30–34편에서 시간과 보호를 다루기 전에는 03편과 17편을 다시 보자.

아래 주제를 누르면 각 편의 실습 폴더가 열린다. README에서 한글판이나 영문판을 골라 읽고, 예상한 결과와 예제의 출력을 비교해 보자.

| 편 | 주제 | 확인할 것 |
| --- | --- | --- |
| 01 | [벅이 제어하는 양](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/01-buck-basics) | 정상상태 유도 |
| 02 | [표본에서 PWM까지](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm) | 읽기와 쓰기 여유 |
| 03 | [차동 출력](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output) | 전류 부호 규약 |
| 04 | [두 코어 기동](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/04-dual-core-startup) | 실행 가능한 루프 |
| 05 | [제어 틱](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/05-control-ticks) | 채널별 실행 횟수 |
| 06 | [CLA 표본 쌍](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/06-cla-sample-pair) | 표본 나이 비교 |
| 07 | [측정 보정](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/07-measurement-calibration) | 물리 단위 복원 |
| 08 | [필터 지연](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/08-filter-delay) | 전환 구간의 계단 응답 |
| 09 | [전류 루프](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/09-current-loop) | 비례항의 위치 |
| 10 | [정전류에서 정전압으로](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/10-cc-cv-transition) | 전류 기준 결정 주체 |
| 11 | [PWM 갱신](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/11-pwm-update) | 반영 주기 식별 |
| 12 | [채널 분배](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/12-channel-sharing) | 합계와 개별 루프 |
| 13 | [호스트 명령](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/13-host-command) | 응답의 의미 |
| 14 | [IPC 소유권](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/14-ipc-ownership) | 버퍼 반환 시점 |
| 15 | [이전 기준이 남은 이유](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/15-stale-reference) | 처음 어긋난 지점 |
| 16 | [원격 측정](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/16-telemetry) | 표시값의 출처 |
| 17 | [고장 대응](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/17-fault-response) | 검출과 정지 구분 |
| 18 | [한 주기 복원](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/18-cycle-reconstruction) | 경로별 근거 연결 |
| 19 | [COFF에서 EABI로](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/19-coff-to-eabi) | 바이너리 호환 전제 |
| 20 | [C28x와 옥텟](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/20-c28x-octets) | 전송 단위 계산 |
| 21 | [주변장치 소유권](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/21-peripheral-ownership) | 프로세서 역할 재배정 |
| 22 | [이더넷 업데이트](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/22-ethernet-update) | 수신과 승인 구분 |
| 23 | [적재와 실행](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/23-load-and-run) | 실행 위치 확인 |
| 24 | [플래시 실행](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/24-flash-execution) | 기록 중 실행 의존성 |
| 25 | [두 코어 복구](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/25-dual-core-recovery) | 이미지 조합 검토 |
| 26 | [션트 전류](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/26-shunt-current) | 이득과 극성 추적 |
| 27 | [전압 측정](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/27-voltage-sensing) | 측정 지점 식별 |
| 28 | [SAR 코드 복원](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/28-sar-decoding) | 18비트 예제 복원 |
| 29 | [정착 오차](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/29-settling-error) | 오차 예산 계산 |
| 30 | [연산 가속기](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/30-math-accelerators) | 마감과 비교 |
| 31 | [하드웨어 트립](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/31-hardware-trip) | 가능한 차단 경로 |
| 32 | [실시간 디버깅](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/32-real-time-debug) | 관찰의 한계 |
| 33 | [역직렬 MOSFET](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/33-back-to-back-mosfets) | 양극성 경로 검토 |
| 34 | [파손 분석](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/34-failure-analysis) | 근거와 원인 구분 |

## 주장 옆에 근거를 남긴다

[TI 제품 페이지](https://www.ti.com/product/TMS320F28377D)는 쓸 수 있는 자원을 알려 준다. [F2837xD 기술 참조 매뉴얼](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf)은 경로를 어떻게 설정할 수 있는지 설명한다. [TI 벅 설계 가이드](https://www.ti.com/lit/ug/tidu986a/tidu986a.pdf)는 다른 계열의 단일 출력 비교 예다. 어느 문서로도 여기서 검토한 응용의 배포 빌드를 식별할 수는 없다.

PC 실습은 정상 입력으로 시작해 한 가지 전제를 바꾸고 거부 사유를 읽어 보자. 실습 수치는 모두 합성값이다. 보드나 전원, 펌웨어 도구는 필요 없다. 한 지점에서는 똑같이 보이다가 다음 지점에서 달라지는 두 행을 나란히 남기는 것이 가장 유용할 때가 많다.

[읽기 안내](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/00-overview) · [구성 결정](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/00-overview/ADR.md)

## 소스 코드 및 테스트

- [C11 소스 코드 및 테스트 색인](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/README.md#c11-on-the-host--pc%EC%97%90%EC%84%9C-c11-%EC%8B%A4%ED%96%89)
- [C11 실습 34편 일괄 검증](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/check-c.sh)
- [Python 실습 안내](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/README.md#python-reference--python-%EA%B8%B0%EC%A4%80-%EA%B3%84%EC%82%B0)
- [전체 실습 목차](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/README.md#all-articles--%EC%A0%84%EC%B2%B4-%EB%AA%A9%EC%B0%A8)
