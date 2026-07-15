# Phase 6 Design — 확장 기능: 중첩 객체(`object`) 필드

## 선정 사유

PLAN.md Phase 6은 후보로 "중첩 객체 필드", "스키마 간 참조 관계", "성능/진행률 표시"를 제시했다. 이 중 "스키마 간 참조 관계"는 PRD 6(범위 제외)에서 명시적으로 제외한 항목이므로 배제하고, PRD 7(향후 고려사항)에 명시된 "중첩 객체 필드"를 선택한다. 현재 생성 규모(PoC, 수십~수만 건)에서 진행률 표시는 우선순위가 낮다고 판단해 이번 Phase 범위에서는 제외한다.

## 목표

`fields` 배열의 각 항목에 `type: "object"`를 허용하고, 해당 필드는 자기 자신의 `fields` 배열(재귀적으로 동일한 스키마 규칙)을 가지도록 한다. 예:

```json
{ "name": "address", "type": "object", "fields": [
    { "name": "street", "type": "string", "length": 12 },
    { "name": "city", "type": "enum", "values": ["Seoul", "Busan"] }
] }
```

## 변경 사항

### 1. `FieldSpec` 재귀 확장 (`src/Config.hpp`)

- `kSupportedFieldTypes`에 `"object"` 추가 (크기 6 -> 7).
- `FieldSpec`에 `std::vector<FieldSpec> fields;` 멤버 추가 (`type == "object"`일 때만 사용). C++17부터 표준적으로 허용되는 self-referential `std::vector` 멤버를 사용한다 (포인터 간접 참조 없이 값으로 보관).

### 2. `Config::parseField` 재귀 처리 (`src/Config.cpp`)

- 기존 최상위 `fields` 파싱 루프(`Config::loadFromFile`)와 개별 필드 파싱(`parseField`)에 공통으로 쓰이는 `parseFieldArray(json, labelPrefix) -> vector<FieldSpec>` 헬퍼를 도입해 중복 없이 재사용한다.
- `type == "object"`인 경우: `fields` 키가 배열이고 비어 있지 않아야 하며, 각 원소를 재귀적으로 `parseField`에 통과시킨다.
- 에러 메시지에 상위 필드 경로를 포함시켜 중첩 위치를 알 수 있게 한다. 예: `field[1] (address).field[0] (street): ...`. 이를 위해 `parseField`/`fieldLabel`이 부모 라벨을 접두어로 받도록 시그니처를 확장한다.

### 3. `DataGenerator::generateField` 재귀 처리 (`src/Generator.cpp`)

- `type == "object"`: 이미 존재하는 `generateRecord(spec.fields)`를 그대로 재사용해 중첩 JSON 객체를 생성한다 (재귀 호출이지만 `generateRecord` -> `generateField` -> (object인 경우) `generateRecord`로 자연스럽게 재귀됨 — 트리 깊이만큼 재귀).

### 4. 샘플/문서 갱신

- `config/sample_config.json`에 `address`(object: `street`, `city`) 필드 예시 추가.
- `CLAUDE.md`의 지원 타입 목록에 `object` 추가.
- `tests/test_config.cpp`에 정상 파싱 + 실패 케이스(`object`인데 `fields` 없음/빈 배열) 추가.
- `tests/test_generator.cpp`에 object 필드가 중첩 JSON 객체로 생성되고 내부 필드 값이 규칙을 만족하는지 확인하는 케이스 추가.

## 영향 범위

- `src/Config.hpp`, `src/Config.cpp`, `src/Generator.cpp`
- `config/sample_config.json`, `CLAUDE.md`
- `tests/test_config.cpp`, `tests/test_generator.cpp`

## 완료 기준

- `object` 타입 필드가 중첩된 JSON 객체로 정상 생성된다 (테스트로 검증).
- `object`인데 `fields`가 없거나 빈 배열이면 config 로드 시점에 명확한 에러로 실패한다.
- 기존 `int`/`float`/`bool`/`string`/`enum`/`date` 동작 및 기존 테스트에는 회귀가 없다.
