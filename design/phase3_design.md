# Phase 3 Design — JSON 출력/입력(I/O) 완성

## 배경

현재 `main.cpp`는 생성한 JSON을 저장만 하고 끝난다. PRD 4.3은 "저장된 JSON 파일을 이후 다른 실행이나 도구에서 다시 불러와 활용할 수 있어야 한다"고 요구하지만, 지금은 이를 확인할 방법이 없다 — 저장이 실제로 config와 일치하는 유효한 JSON을 만들었는지 검증하는 단계가 없다.

## 목표

생성 직후 결과 JSON을 다시 읽어(load-back) 다음을 검증함으로써, "저장된 JSON을 신뢰하고 재사용할 수 있다"는 요구사항을 실행마다 자동으로 보장한다.

- 파일이 유효한 JSON 배열인지
- 레코드 수가 `config.count`와 일치하는지
- 각 레코드가 `fields`에 정의된 모든 필드 이름을 키로 가지고 있는지

이 검증은 별도 명령이 아니라, 매 실행의 마지막 단계로 자동 수행한다 (PoC 단계에서 "생성 -> 저장 -> 재로드 검증"을 한 배치 안에서 끝내는 것이 사용자 입장에서 가장 단순함).

## 변경 사항

### 1. `Config`에 재로드 검증 함수 추가

`src/Config.hpp`/`Config.cpp`에 자유 함수 추가:

```cpp
// Re-reads a previously written dataset file and checks it against config
// (record count, and that every field name is present in each record).
// Throws std::runtime_error on mismatch.
void verifyDataset(const std::string& path, const Config& config);
```

파싱은 기존 `loadFromFile`과 마찬가지로 `nlohmann::json`을 사용하되, 로직은 Config가 아니라 데이터셋 형태(배열)를 다루므로 별도 함수로 분리한다.

### 2. `main.cpp` 반영

저장 직후 `ddg::verifyDataset(config.output, config)`를 호출한다. 검증 실패 시 기존과 동일하게 예외를 던지고 `catch` 블록에서 에러 메시지와 함께 종료 코드 1로 종료한다 (Phase 4에서 종료 코드 규약을 다듬을 예정이므로 여기서는 기존 catch 흐름을 그대로 재사용).

성공 시 출력 메시지에 검증 완료 사실을 덧붙인다: `generated 20 records -> output/data.json (verified)`.

## 영향 범위

- `src/Config.hpp`, `src/Config.cpp`: `verifyDataset` 추가.
- `src/main.cpp`: 저장 후 검증 호출 추가.

## 완료 기준

- 정상 실행 시 저장된 JSON을 재로드하여 레코드 수와 필드 구성이 일치함을 확인하고, "(verified)"가 포함된 성공 메시지가 출력된다.
- (수동 검증) 저장된 JSON 파일을 강제로 손상시킨 뒤 같은 config로 재검증 로직만 단독 호출하면 실패를 감지한다 — 이 케이스는 Phase 5에서 자동화된 테스트로 다시 다룬다.
