# TEST.md - cli-anything-creo Test Plan and Results

## Test Inventory Plan

| Test File | Type | Estimated Tests |
|-----------|------|-----------------|
| `test_core.py` | Unit tests | ~7 tests |
| `test_full_e2e.py` | E2E + CLI subprocess | ~8 tests |

## Unit Test Plan (`test_core.py`)

### `session.py`
- session default status
- record, undo, redo
- session save to JSON

### `creo_backend.py`
- parse registration file
- workspace status structure
- official learning path structure
- sample search return shape
- queue datum-plane actions

## E2E Test Plan (`test_full_e2e.py`)

### Backend workflow tests
- real workspace status
- real registration inspection
- real KB search for `ProFeatureWithoptionsCreate`
- real doctor run with loaded JSON report
- queue and inspect pending plane actions

### CLI subprocess tests
- `--help`
- `--json workspace status`
- `--json sample find TestExtrude`
- `--json guide next`

Results will be appended after the test run.

---

## Test Results

**Date**: 2026-04-02
**Platform**: Windows 11 - Python 3.14.3 - pytest 9.0.2
**Command**: `python -m pytest cli_anything\creo\tests -v --tb=no`

```text
cli_anything/creo/tests/test_core.py::test_session_default_status PASSED
cli_anything/creo/tests/test_core.py::test_session_record_and_undo_redo PASSED
cli_anything/creo/tests/test_core.py::test_session_save PASSED
cli_anything/creo/tests/test_core.py::test_parse_registration_file PASSED
cli_anything/creo/tests/test_core.py::test_workspace_status_structure PASSED
cli_anything/creo/tests/test_core.py::test_official_learning_path_structure PASSED
cli_anything/creo/tests/test_core.py::test_find_samples_returns_shape PASSED
cli_anything/creo/tests/test_full_e2e.py::TestBackend::test_workspace_status_real PASSED
cli_anything/creo/tests/test_full_e2e.py::TestBackend::test_registry_show_real PASSED
cli_anything/creo/tests/test_full_e2e.py::TestBackend::test_kb_search_real PASSED
cli_anything/creo/tests/test_full_e2e.py::TestBackend::test_doctor_real PASSED
cli_anything/creo/tests/test_full_e2e.py::TestCLISubprocess::test_help PASSED
cli_anything/creo/tests/test_full_e2e.py::TestCLISubprocess::test_workspace_status_json PASSED
cli_anything/creo/tests/test_full_e2e.py::TestCLISubprocess::test_sample_find_json PASSED
cli_anything/creo/tests/test_full_e2e.py::TestCLISubprocess::test_guide_next_json PASSED

============================= 15 passed in 3.02s =============================
```

### Summary

| Metric | Value |
|--------|-------|
| Total tests | 15 |
| Passed | 15 |
| Failed | 0 |
| Pass rate | 100% |
| Execution time | 3.02s |

### Coverage Notes

- Unit coverage includes session state, undo/redo, persistence, registration parsing, workspace inspection, and sample discovery.
- E2E coverage includes real local `npm`-backed KB search, real Toolkit doctor execution, registration inspection, and CLI subprocess execution.
- Validation covers the practical learning loop for local official Creo API work, not direct Creo in-process feature execution.
