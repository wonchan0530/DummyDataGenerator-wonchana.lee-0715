# Phase 1 Design — 설정 파일 스키마 검증 강화

## 배경

현재 `Config::loadFromFile`(`src/Config.cpp`)은 최소한의 파싱만 수행한다.

- `output`/`count`/`fields` 키의 존재 여부만 확인하고, 값의 형식(타입 오류, 음수 등)은 검사하지 않는다.
- 필드의 `type`은 여기서 검증되지 않고, 실제 생성 시점(`Generator::generateField`)에서야 "unknown field type" 예외로 드러난다 — PRD 4.5(오류 처리)가 요구하는 "설정 단계에서 명확한 오류"에 미치지 못한다.
- 어떤 필드(몇 번째, 이름이 무엇인지)에서 문제가 발생했는지 에러 메시지에 나타나지 않는다.
- `min > max`, 음수 `count`/`length` 같은 논리적으로 잘못된 값은 통과된다.

## 목표 (PRD 4.5 대응)

config 파일의 문제를 **로드 시점**에 최대한 잡아내고, 에러 메시지에 문제 위치(필드 인덱스/이름)를 포함한다.

## 변경 사항

### 1. 지원 타입의 단일 출처 정리

`Generator.cpp`에 하드코딩된 타입 목록("int"/"float"/"bool"/"string")을 `Config.hpp`에 `kSupportedFieldTypes` (또는 유사한 상수 집합)로 옮기고, `Config`와 `Generator` 양쪽에서 재사용한다. 새 타입 추가 시(Phase 2) 한 곳만 수정하면 되도록 한다.

### 2. `Config::loadFromFile` 검증 강화

- `count`: 정수이며 `>= 0`. 음수면 `"count must be >= 0, got: -5"` 형태로 실패.
- `fields`: 배열이어야 하며(타입 체크), 비어 있으면 실패(기존 유지).
- 각 field 원소마다:
  - `name`, `type`이 문자열이며 비어 있지 않아야 함.
  - `type`이 지원 타입 집합에 속해야 함 (이 시점에 실패 — Generator까지 갈 필요 없음).
  - 숫자형(`int`, `float`)은 `min <= max`.
  - `string`은 `length >= 0`.
  - 실패 시 메시지에 `필드 인덱스`와 `name`(있는 경우)을 포함: 예) `"field[2] (username): length must be >= 0, got: -1"`.
- JSON 파싱 자체가 실패하는 경우(`nlohmann::json::parse_error`)를 잡아서 `"invalid JSON in config file: <원인>"`으로 재던짐.

### 3. 에러 처리 방식

모든 검증 실패는 기존과 동일하게 `std::runtime_error`로 던진다 (호출부인 `main.cpp`가 이미 `catch (const std::exception&)`로 일괄 처리하고 있으므로 변경 불필요).

## 영향 범위

- `src/Config.hpp`, `src/Config.cpp`: 검증 로직 및 공용 타입 상수 추가.
- `src/Generator.cpp`: 하드코딩된 타입 분기 대신 공용 상수를 참조하도록 수정(동작은 동일, 유지보수성 개선).
- `config/sample_config.json`: 변경 없음 (기존 config는 여전히 유효해야 함).

## 완료 기준

- 다음 config들이 로드 시점에 구체적인 에러 메시지로 실패한다.
  1. `count`가 음수
  2. `fields` 원소에 `type`이 지원되지 않는 값
  3. numeric 필드에서 `min > max`
  4. `string` 필드에서 `length < 0`
  5. `fields`의 원소에 `name` 또는 `type` 누락
- 기존 `config/sample_config.json`은 변경 없이 정상 동작한다.
