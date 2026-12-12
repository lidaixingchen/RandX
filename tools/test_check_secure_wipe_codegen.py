"""验证安全擦除机器码检查器的范围、顺序和失败语义。"""
from pathlib import Path
import tempfile
from contextlib import redirect_stdout
import io
import unittest
from unittest.mock import patch

import check_secure_wipe_codegen as audit


TARGET_STACK_OFFSET: int = 0x20
TARGET_PAIR_BYTES: int = 2
PAIR_COUNT: int = 2
SINGLE_COUNT: int = 1
CODE_ADDRESS_BASE: int = 0x1000
POINTER_LOOP_START_INDEX: int = 2
POINTER_LOOP_BACKEDGE: str = f"{CODE_ADDRESS_BASE + POINTER_LOOP_START_INDEX:x} <probe+0x2>"
POINTER_LOOP_BYTES: int = 4
INDEXED_LOOP_BYTES: int = 0x29
HIGH_POINTER_VALUE: int = 0x0000012340001000


def function_code(instructions: list[tuple[str, str]]) -> audit.FunctionCode:
    if instructions[-1][0] not in {"ret", "call"}:
        instructions = [*instructions, ("ret", "")]
    return audit.FunctionCode("probe", CODE_ADDRESS_BASE, [
        audit.Instruction(CODE_ADDRESS_BASE + index, mnemonic, operands, None, None)
        for index, (mnemonic, operands) in enumerate(instructions)])


def pointer_byte_loop(
    copy: tuple[str, str],
    step: tuple[str, str],
    comparison: tuple[str, str],
    store_address: str = "(%rdi)",
) -> audit.FunctionCode:
    return function_code([
        ("lea", f"0x{POINTER_LOOP_BYTES:x}(%rcx),%rdx"),
        ("mov", "%rcx,%r8"),
        copy,
        step,
        comparison,
        ("movb", f"$0x0,{store_address}"),
        ("jne", POINTER_LOOP_BACKEDGE),
    ])


class RangeTests(unittest.TestCase):
    def test_windows_source_paths_and_instructions_are_separate(self):
        parsed = audit.parse_objdump("00001000 <probe>:\nC:/repo/file.hpp:23\n 1000: 90 nop\n")
        self.assertEqual(parsed[0].instructions[0].source_line, 23)
        self.assertEqual(parsed[0].instructions[0].source_path, "C:/repo/file.hpp")

    def test_rep_stos_requires_zero_value_and_exact_extent(self):
        code = function_code([("lea", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x25,%ecx"), ("rep", "stos %al,(%rdi)")])
        self.assertTrue(audit._covers(code, audit.Address("rsp", TARGET_STACK_OFFSET), 37))
        self.assertFalse(audit._covers(code, audit.Address("rsp", TARGET_STACK_OFFSET), 38))
        code.instructions[1] = audit.Instruction(0x1001, "mov", "$0x1,%eax", None, None)
        self.assertFalse(audit._covers(code, audit.Address("rsp", 32), 37))

    def test_nonzero_rep_stos_advances_pointer_and_consumes_count(self):
        registers: dict[str, audit.Address | audit.Constant | None] = {
            "rax": audit.Constant(1), "rcx": audit.Constant(PAIR_COUNT),
            "rdi": audit.Address("rsp", TARGET_STACK_OFFSET),
        }
        instruction: audit.Instruction = audit.Instruction(0x1000, "rep", "stos %al,(%rdi)", None, None)
        audit._execute_register_instruction(instruction, registers)
        self.assertEqual(registers["rdi"], audit.Address("rsp", TARGET_STACK_OFFSET + PAIR_COUNT))
        self.assertEqual(registers["rcx"], audit.Constant(0))

        code = function_code([
            ("lea", "0x20(%rsp),%rdi"), ("mov", "$0x2,%ecx"), ("mov", "$0x1,%eax"),
            ("rep", "stos %al,(%rdi)"), ("xor", "%eax,%eax"), ("rep", "stos %al,(%rdi)"),
            ("ret", ""),
        ])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), TARGET_PAIR_BYTES)[0], audit.Status.FAIL)

    def test_rep_scan_preserves_possible_remaining_count(self):
        registers = {"rcx": audit.Constant(PAIR_COUNT), "rdi": audit.Address("arg0")}
        instruction = audit.Instruction(0x1000, "repz", "scas %es:(%rdi),%al", None, None)
        audit._execute_register_instruction(instruction, registers)
        self.assertNotIn("rcx", registers)
        self.assertNotIn("rdi", registers)

    def test_rep_load_updates_accumulator_knowledge(self):
        registers = {"rax": audit.Constant(0), "rcx": audit.Constant(SINGLE_COUNT),
            "rsi": audit.Address("arg0")}
        instruction = audit.Instruction(0x1000, "rep", "lods %ds:(%rsi),%al", None, None)
        audit._execute_register_instruction(instruction, registers)
        self.assertEqual(registers["rcx"], audit.Constant(0))
        self.assertNotIn("rax", registers)
        self.assertNotIn("rsi", registers)

    def test_zero_rep_stos_covers_successive_known_pointer_ranges(self):
        code = function_code([
            ("lea", "0x20(%rsp),%rdi"), ("mov", "$0x2,%ecx"), ("xor", "%eax,%eax"),
            ("rep", "stos %al,(%rdi)"), ("mov", "$0x2,%ecx"), ("rep", "stos %al,(%rdi)"),
            ("ret", ""),
        ])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), 4)[0], audit.Status.PASS)

    def test_unknown_repeat_count_invalidates_pointer_before_later_stos(self):
        code = function_code([
            ("lea", "0x20(%rsp),%rdi"), ("mov", "%rdx,%rcx"), ("mov", "$0x1,%eax"),
            ("rep", "stos %al,(%rdi)"), ("xor", "%eax,%eax"), ("mov", "$0x2,%ecx"),
            ("rep", "stos %al,(%rdi)"), ("ret", ""),
        ])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), TARGET_PAIR_BYTES)[0], audit.Status.FAIL)

    def test_rep_stos_zero_detection_uses_the_stored_element_width(self):
        cases: tuple[tuple[str, int, str], ...] = (
            ("$0x100,%rax", 1, "%al"),
            ("$0x10000,%rax", 2, "%ax"),
            ("$0x100000000,%rax", 4, "%eax"),
            ("$0x0,%rax", 8, "%rax"),
        )
        for value, byte_width, source in cases:
            with self.subTest(source=source):
                code = function_code([
                    ("lea", "0x20(%rsp),%rdi"), ("mov", value), ("mov", "$0x1,%ecx"),
                    ("rep", f"stos {source},(%rdi)"), ("ret", ""),
                ])
                self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), byte_width)[0], audit.Status.PASS)

    def test_rep_stos_respects_reverse_direction(self):
        code = function_code([
            ("lea", "0x21(%rsp),%rdi"), ("mov", "$0x2,%ecx"), ("xor", "%eax,%eax"),
            ("std", ""), ("rep", "stos %al,(%rdi)"), ("cld", ""), ("ret", ""),
        ])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), TARGET_PAIR_BYTES)[0], audit.Status.PASS)

    def test_unknown_direction_cannot_prove_rep_stos_range(self):
        code = function_code([
            ("lea", "0x20(%rsp),%rdi"), ("mov", "$0x2,%ecx"), ("xor", "%eax,%eax"),
            ("std", ""), ("popfq", ""), ("rep", "stos %al,(%rdi)"), ("ret", ""),
        ])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), TARGET_PAIR_BYTES)[0], audit.Status.FAIL)

    def test_direction_state_merges_to_unknown_across_branches(self):
        code = function_code([
            ("test", "%rdx,%rdx"), ("je", "1004 <probe+0x4>"), ("jmp", "1005 <probe+0x5>"),
            ("nop", ""), ("std", ""), ("lea", "0x21(%rsp),%rdi"), ("mov", "$0x2,%ecx"),
            ("xor", "%eax,%eax"), ("rep", "stos %al,(%rdi)"), ("cld", ""), ("ret", ""),
        ])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), TARGET_PAIR_BYTES)[0], audit.Status.FAIL)

    def test_32_bit_unknown_write_keeps_only_zero_extended_high_bits_known(self):
        registers: dict[str, audit.Address | audit.Constant | None] = {
            "rax": audit.Address("arg0"), "rdx": audit.Address("arg1"),
        }
        instruction: audit.Instruction = audit.Instruction(0x1000, "movl", "%edx,%eax", None, None)
        audit._execute_register_instruction(instruction, registers)
        self.assertEqual(registers["rax"], audit.Constant(0, audit.HIGH_DWORD_MASK))

    def test_initialization_does_not_satisfy_post_consume_requirement(self):
        code = function_code([("lea", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x25,%ecx"), ("rep", "stos %al,(%rdi)"),
            ("lea", "0x20(%rsp),%rcx"), ("mov", "$0x25,%edx"),
            ("call", "2000 <consumeBytes>")])
        self.assertFalse(audit._has_exact_post_consume_wipe(code, 37)[0])

    def test_wrong_object_does_not_satisfy_wipe(self):
        code = function_code([("mov", "%rdx,%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x30,%ecx"), ("rep", "stos %al,(%rdi)")])
        self.assertTrue(audit._covers(code, audit.Address("arg1"), audit.CHACHA_STATE_BYTES))
        self.assertFalse(audit._covers(code, audit.Address("arg0"), audit.CHACHA_STATE_BYTES))

    def test_pointer_spill_and_reload_preserve_target_identity(self):
        code = function_code([("mov", "%rcx,0x20(%rsp)"), ("mov", "0x20(%rsp),%rdi"),
            ("xor", "%eax,%eax"), ("mov", "$0x30,%ecx"), ("rep", "stos %al,(%rdi)")])
        self.assertTrue(audit._covers(code, audit.Address("arg0"), audit.CHACHA_STATE_BYTES))

    def test_overlapping_byte_store_invalidates_pointer_spill(self):
        code = function_code([("mov", "%rcx,0x28(%rsp)"), ("movb", "$0x1,0x29(%rsp)"),
            ("mov", "0x28(%rsp),%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x30,%ecx"), ("rep", "stos %al,(%rdi)")])
        self.assertFalse(audit._covers(code, audit.Address("arg0"), audit.CHACHA_STATE_BYTES))

    def test_same_start_different_width_invalidates_pointer_spill(self):
        code = function_code([("mov", "%rcx,0x28(%rsp)"), ("movl", "$0x1,0x28(%rsp)"),
            ("mov", "0x28(%rsp),%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x30,%ecx"), ("rep", "stos %al,(%rdi)")])
        self.assertFalse(audit._covers(code, audit.Address("arg0"), audit.CHACHA_STATE_BYTES))

    def test_write_to_disjoint_stack_slot_preserves_pointer_spill(self):
        code = function_code([("mov", "%rcx,0x20(%rsp)"), ("movb", "$0x1,0x30(%rsp)"),
            ("mov", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x30,%ecx"), ("rep", "stos %al,(%rdi)")])
        self.assertTrue(audit._covers(code, audit.Address("arg0"), audit.CHACHA_STATE_BYTES))

    def test_partial_width_reload_does_not_preserve_pointer_address(self):
        code = function_code([("mov", "%rcx,0x20(%rsp)"), ("movl", "0x20(%rsp),%edi"),
            ("xor", "%eax,%eax"), ("mov", "$0x30,%ecx"), ("rep", "stos %al,(%rdi)")])
        self.assertFalse(audit._covers(code, audit.Address("arg0"), audit.CHACHA_STATE_BYTES))

    def test_register_based_stack_store_invalidates_overlapping_pointer_spill(self):
        code = function_code([("mov", "%rcx,0x28(%rsp)"), ("lea", "0x28(%rsp),%rax"),
            ("movb", "$0x1,0x1(%rax)"), ("mov", "0x28(%rsp),%rdi"),
            ("xor", "%eax,%eax"), ("mov", "$0x30,%ecx"), ("rep", "stos %al,(%rdi)")])
        self.assertFalse(audit._covers(code, audit.Address("arg0"), audit.CHACHA_STATE_BYTES))

    def test_rep_stos_invalidates_overlapping_pointer_spill(self):
        code = function_code([("mov", "%rcx,0x20(%rsp)"), ("lea", "0x20(%rsp),%rdi"),
            ("xor", "%eax,%eax"), ("mov", "$0x1,%ecx"), ("rep", "stos %al,(%rdi)"),
            ("mov", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x30,%ecx"), ("rep", "stos %al,(%rdi)")])
        self.assertFalse(audit._covers(code, audit.Address("arg0"), audit.CHACHA_STATE_BYTES))

    def test_arithmetic_stack_write_invalidates_overlapping_pointer_spill(self):
        for mnemonic, operands in (("addb", "$0x1,0x29(%rsp)"),
                ("subb", "$0x1,0x29(%rsp)"), ("incb", "0x29(%rsp)"),
                ("andb", "$0x0,0x29(%rsp)"), ("xorb", "$0x1,0x29(%rsp)")):
            with self.subTest(mnemonic=mnemonic):
                code = function_code([("mov", "%rcx,0x28(%rsp)"), (mnemonic, operands),
                    ("mov", "0x28(%rsp),%rdi"), ("xor", "%eax,%eax"),
                    ("mov", "$0x30,%ecx"), ("rep", "stos %al,(%rdi)")])
                self.assertFalse(audit._covers(code, audit.Address("arg0"), audit.CHACHA_STATE_BYTES))

    def test_negative_index_stack_write_invalidates_overlapping_pointer_spill(self):
        code = function_code([("mov", "%rcx,0x28(%rsp)"), ("mov", "$-0x1,%rax"),
            ("movb", "$0x1,0x2a(%rsp,%rax,1)"), ("mov", "0x28(%rsp),%rdi"),
            ("xor", "%eax,%eax"), ("mov", "$0x30,%ecx"), ("rep", "stos %al,(%rdi)")])
        self.assertFalse(audit._covers(code, audit.Address("arg0"), audit.CHACHA_STATE_BYTES))

    def test_scaled_index_wrap_invalidates_overlapping_pointer_spill(self):
        code = function_code([("mov", "%rcx,0x28(%rsp)"), ("movabs", "$0x2000000000000000,%rax"),
            ("movb", "$0x1,0x29(%rsp,%rax,8)"), ("mov", "0x28(%rsp),%rdi"),
            ("xor", "%eax,%eax"), ("mov", "$0x30,%ecx"), ("rep", "stos %al,(%rdi)")])
        self.assertFalse(audit._covers(code, audit.Address("arg0"), audit.CHACHA_STATE_BYTES))

    def test_unknown_configuration_is_undetermined(self):
        self.assertEqual(audit._audit_registered_configuration(
            {"kind": "clang", "target": "x86_64-w64-mingw32"}, "").status, audit.Status.UNDETERMINED)
        self.assertEqual(audit.audit_disassembly("unsupported format").status, audit.Status.UNDETERMINED)

    def test_registered_mingw_gcc_versions_are_explicit(self):
        info: dict[str, object] = {
            "kind": "gcc",
            "target": "x86_64-w64-mingw32",
            "version": "",
        }
        passed: audit.CaseResult = audit.CaseResult(audit.Status.PASS, [], {})
        for version in ("16.1.0", "16.2.0"):
            with self.subTest(version=version), patch.object(
                audit, "audit_disassembly", return_value=passed
            ) as recognize:
                info["version"] = f"g++.exe (Rev4, Built by MSYS2 project) {version}"
                result: audit.CaseResult = audit._audit_registered_configuration(
                    info, "machine code", "unwind data", False, "DWARF data"
                )
                self.assertIs(result, passed)
                recognize.assert_called_once_with("machine code", "unwind data", False, "DWARF data")

        for version in ("16.2.1", "16.3.0", "17.1.0"):
            with self.subTest(version=version), patch.object(audit, "audit_disassembly") as recognize:
                info["version"] = f"g++.exe (Rev4, Built by MSYS2 project) {version}"
                result: audit.CaseResult = audit._audit_registered_configuration(info, "machine code")
                self.assertEqual(result.status, audit.Status.UNDETERMINED)
                recognize.assert_not_called()

    def test_unrolled_loop_requires_every_byte_in_the_stride(self):
        code = function_code([("lea", "0x20(%rsp),%rax"), ("lea", "0x60(%rsp),%rdx"),
            ("movb", "$0x0,(%rax)"), ("add", "$0x2,%rax"),
            ("movb", "$0x0,-0x1(%rax)"), ("cmp", "%rax,%rdx"), ("jne", "1002 <probe+0x2>")])
        self.assertTrue(audit._covers(code, audit.Address("rsp", 32), 64))
        code.instructions[4] = audit.Instruction(0x1004, "nop", "", None, None)
        self.assertFalse(audit._covers(code, audit.Address("rsp", 32), 64))

    def test_indexed_exception_loop_has_the_full_extent(self):
        code = function_code([("xor", "%eax,%eax"), ("movb", "$0x0,0x20(%rsp,%rax,1)"),
            ("add", "$0x1,%rax"), ("cmp", "$0x29,%rax"), ("jne", "1001 <probe+0x1>")])
        self.assertTrue(audit._covers(code, audit.Address("rsp", 32), 41))
        self.assertFalse(audit._covers(code, audit.Address("rsp", 32), 42))

    def test_pointer_byte_loop_proves_its_compare_before_store(self):
        code = function_code([("lea", "0x2(%rcx),%rdx"), ("mov", "%rcx,%r8"),
            ("mov", "%r8,%rdi"), ("add", "$0x1,%r8"), ("cmp", "%rdx,%r8"),
            ("movb", "$0x0,(%rdi)"), ("jne", "1002 <probe+0x2>")])
        wipes = [wipe for wipe in audit.find_byte_zero_loops(code) if wipe.form == "byte-loop"]
        self.assertTrue(any(wipe.start == audit.Address("arg0") and wipe.size == 2
                            and wipe.comparison_instruction == 4 for wipe in wipes))
        self.assertEqual(audit._path_coverage(code, audit.Address("arg0"), 2)[0], audit.Status.PASS)

    def test_pointer_byte_loop_requires_full_width_pointer_operations(self):
        cases: tuple[tuple[str, tuple[str, str], tuple[str, str], tuple[str, str], str, bool], ...] = (
            ("implicit full width", ("mov", "%r8,%rdi"), ("add", "$0x1,%r8"),
             ("cmp", "%rdx,%r8"), "(%rdi)", True),
            ("explicit full width", ("movq", "%r8,%rdi"), ("addq", "$0x1,%r8"),
             ("cmpq", "%rdx,%r8"), "(%rdi)", True),
            ("dword step", ("mov", "%r8,%rdi"), ("addl", "$0x1,%r8d"),
             ("cmpl", "%edx,%r8d"), "(%rdi)", False),
            ("dword step with full comparison", ("mov", "%r8,%rdi"),
             ("addl", "$0x1,%r8d"), ("cmpq", "%rdx,%r8"), "(%rdi)", False),
            ("dword comparison", ("mov", "%r8,%rdi"), ("addq", "$0x1,%r8"),
             ("cmpl", "%edx,%r8d"), "(%rdi)", False),
            ("dword copy", ("mov", "%r8d,%edi"), ("addq", "$0x1,%r8"),
             ("cmpq", "%rdx,%r8"), "(%rdi)", False),
            ("non-add step", ("mov", "%r8,%rdi"), ("movq", "$0x1,%r8"),
             ("cmpq", "%rdx,%r8"), "(%rdi)", False),
            ("non-cmp bound", ("mov", "%r8,%rdi"), ("addq", "$0x1,%r8"),
             ("mov", "%rdx,%r8"), "(%rdi)", False),
            ("dword addressing base", ("mov", "%r8,%rdi"), ("addq", "$0x1,%r8"),
             ("cmpq", "%rdx,%r8"), "(%edi)", False),
            ("offset addressing", ("mov", "%r8,%rdi"), ("addq", "$0x1,%r8"),
             ("cmpq", "%rdx,%r8"), "0x1(%rdi)", False),
        )
        for name, copy, step, comparison, store_address, expected in cases:
            with self.subTest(case=name):
                code = pointer_byte_loop(copy, step, comparison, store_address)
                wipes = [wipe for wipe in audit.find_byte_zero_loops(code) if wipe.form == "byte-loop"]
                self.assertEqual(bool(wipes), expected)
                status = audit._path_coverage(code, audit.Address("arg0"), POINTER_LOOP_BYTES)[0]
                self.assertEqual(status == audit.Status.PASS, expected)
                if expected:
                    self.assertEqual(wipes[0].comparison_instruction, 4)

    def test_dword_pointer_step_zero_extends_a_high_address(self):
        registers: dict[str, audit.Address | audit.Constant | None] = {
            "r8": audit.Address("arg0", HIGH_POINTER_VALUE),
        }
        instruction: audit.Instruction = audit.Instruction(CODE_ADDRESS_BASE, "addl", "$0x1,%r8d", None, None)
        audit._execute_register_instruction(instruction, registers)
        result = registers["r8"]
        self.assertEqual(result, audit.Constant(0, audit.HIGH_DWORD_MASK))

    def test_reviewed_pointer_loop_rejects_partial_step_and_comparison_width(self):
        cases: tuple[tuple[str, tuple[str, str], tuple[str, str], bool], ...] = (
            ("full width", ("addq", "$0x1,%rdi"), ("cmpq", "%rdx,%rdi"), True),
            ("dword step", ("addl", "$0x1,%edi"), ("cmpl", "%edx,%edi"), False),
            ("dword comparison", ("addq", "$0x1,%rdi"), ("cmpl", "%edx,%edi"), False),
        )
        for name, step, comparison, expected in cases:
            with self.subTest(case=name):
                code = function_code([
                    ("lea", f"0x{POINTER_LOOP_BYTES:x}(%rcx),%rdx"),
                    ("mov", "%rcx,%rdi"),
                    ("movb", "$0x0,(%rdi)"),
                    step,
                    comparison,
                    ("jne", POINTER_LOOP_BACKEDGE),
                ])
                wipes = [wipe for wipe in audit.find_reviewed_zero_ranges(code) if wipe.form == "byte-loop"]
                self.assertEqual(bool(wipes), expected)
                status = audit._path_coverage(code, audit.Address("arg0"), POINTER_LOOP_BYTES)[0]
                self.assertEqual(status == audit.Status.PASS, expected)

    def test_indexed_byte_loop_keeps_its_32_bit_counter(self):
        code = function_code([
            ("xor", "%eax,%eax"),
            ("movb", "$0x0,0x20(%rsp,%rax,1)"),
            ("addl", "$0x1,%eax"),
            ("cmpl", f"$0x{INDEXED_LOOP_BYTES:x},%eax"),
            ("jne", "1001 <probe+0x1>"),
        ])
        wipes = [wipe for wipe in audit.find_reviewed_zero_ranges(code) if wipe.form == "indexed-byte-loop"]
        self.assertTrue(any(wipe.size == INDEXED_LOOP_BYTES for wipe in wipes))
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), INDEXED_LOOP_BYTES)[0], audit.Status.PASS)

    def test_pointer_byte_loop_requires_a_comparison_instruction(self):
        code = function_code([("lea", "0x2(%rcx),%rdx"), ("mov", "%rcx,%r8"),
            ("mov", "%r8,%rdi"), ("add", "$0x1,%r8"), ("mov", "%rdx,%r8"),
            ("movb", "$0x0,(%rdi)"), ("jne", "1002 <probe+0x2>")])
        self.assertEqual(audit._path_coverage(code, audit.Address("arg0"), 2)[0], audit.Status.UNDETERMINED)

    def test_pointer_byte_loop_preserves_its_final_pointer(self):
        code = function_code([("lea", "0x2(%rcx),%rdx"), ("mov", "%rcx,%r8"),
            ("mov", "%r8,%rdi"), ("add", "$0x1,%r8"), ("cmp", "%rdx,%r8"),
            ("movb", "$0x0,(%rdi)"), ("jne", "1002 <probe+0x2>"),
            ("movb", "$0x0,(%r8)")])
        self.assertEqual(audit._path_coverage(code, audit.Address("arg0"), 3)[0], audit.Status.PASS)

    def test_material_initialization_loop_precedes_proven_wipe(self):
        code = function_code([("lea", "0x20(%rsp),%rdi"), ("mov", "$0x2,%ecx"),
            ("movb", "$0x1,(%rdi)"), ("add", "$0x1,%rdi"),
            ("sub", "$0x1,%ecx"), ("jne", "1002 <probe+0x2>"),
            ("lea", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x2,%ecx"), ("rep", "stos %al,(%rdi)")])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", 32), 2)[0], audit.Status.PASS)

    def test_pointer_byte_loop_rejects_a_different_store_address(self):
        code = function_code([("lea", "0x2(%rcx),%rdx"), ("mov", "%rcx,%r8"),
            ("mov", "%rdx,%rdi"), ("add", "$0x1,%r8"), ("cmp", "%rdx,%r8"),
            ("movb", "$0x0,(%rdi)"), ("jne", "1002 <probe+0x2>")])
        self.assertNotEqual(audit._path_coverage(code, audit.Address("arg0"), 2)[0], audit.Status.PASS)

    def test_pointer_byte_loop_rejects_reversed_extent(self):
        code = function_code([("lea", "-0x2(%rcx),%rdx"), ("mov", "%rcx,%r8"),
            ("mov", "%r8,%rdi"), ("add", "$0x1,%r8"), ("cmp", "%rdx,%r8"),
            ("movb", "$0x0,(%rdi)"), ("jne", "1002 <probe+0x2>")])
        self.assertFalse(any(wipe.form == "byte-loop" for wipe in audit.find_byte_zero_loops(code)))
        self.assertNotEqual(audit._path_coverage(code, audit.Address("arg0"), 2)[0], audit.Status.PASS)

    def test_indexed_loop_with_wrong_initial_counter_does_not_cover_prefix(self):
        code = function_code([("mov", "$0x1,%eax"), ("movb", "$0x0,0x20(%rsp,%rax,1)"),
            ("add", "$0x1,%rax"), ("cmp", "$0x3,%rax"), ("jne", "1001 <probe+0x1>")])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", 32), 3)[0], audit.Status.FAIL)

    def test_normal_seed_wipe_does_not_cover_exception_exit(self):
        prefix = [("mov", "%rcx,%rsi"), ("movl", "$0x1,(%rsi)"),
            ("lea", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x2c,%ecx"), ("rep", "stos %al,(%rdi)"), ("ret", "")]
        code = function_code(prefix + [("call", "2000 <_Unwind_Resume>")])
        code.name = "RandX::ChaCha20::reseed()"
        self.assertTrue(audit._lifecycle_checks([code])["reseed_seed"]["passed"])
        self.assertFalse(audit._lifecycle_checks([code])["reseed_seed_exception"]["passed"])
        code = function_code(prefix + [("lea", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x2c,%ecx"), ("rep", "stos %al,(%rdi)"), ("call", "2000 <_Unwind_Resume>")])
        code.name = "RandX::ChaCha20::reseed()"
        self.assertFalse(audit._lifecycle_checks([code])["reseed_seed_exception"]["passed"])
        self.assertEqual(audit._lifecycle_checks([code])["reseed_seed_exception"]["status"], "undetermined")

    def test_initialization_requires_a_positive_control(self):
        invalid = function_code([("ret", "")])
        invalid.name = "randx_audit_triangular_invalid"
        degenerate = function_code([("ret", "")])
        degenerate.name = "randx_audit_triangular_degenerate"
        valid = function_code([("call", "2000 <RandX::detail::CreateDefaultEngine()>")])
        valid.name = "randx_audit_triangular_valid"
        checks = audit._initialization_checks([invalid, degenerate, valid])
        self.assertTrue(all(check["passed"] for check in checks.values()))
        self.assertFalse(audit._initialization_checks([invalid, degenerate])["triangular_first_valid"]["passed"])


class ControlFlowTests(unittest.TestCase):
    def test_ax_condition_keeps_its_word_width(self):
        code = function_code([
            ("mov", "$0x10000,%rax"), ("test", "%ax,%ax"), ("je", "1007 <probe+0x7>"),
            ("lea", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"), ("mov", "$0x2,%ecx"),
            ("rep", "stos %al,(%rdi)"), ("ret", ""),
        ])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), TARGET_PAIR_BYTES)[0], audit.Status.FAIL)

    def test_mixed_byte_writes_preserve_high_byte_position(self):
        code = function_code([
            ("mov", "$0x1234,%rax"), ("movb", "$0x56,%ah"), ("movb", "$0x78,%al"),
            ("cmp", "$0x5678,%rax"), ("jne", "1009 <probe+0x9>"),
            ("lea", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"), ("mov", "$0x2,%ecx"),
            ("rep", "stos %al,(%rdi)"), ("ret", ""),
        ])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), TARGET_PAIR_BYTES)[0], audit.Status.PASS)

    def test_and_byte_updates_only_the_selected_slice(self):
        code = function_code([
            ("mov", "$0x10000,%rax"), ("andb", "$0xff,%al"), ("cmp", "$0x10000,%rax"),
            ("jne", "1008 <probe+0x8>"), ("lea", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x2,%ecx"), ("rep", "stos %al,(%rdi)"), ("ret", ""),
        ])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), TARGET_PAIR_BYTES)[0], audit.Status.PASS)

    def test_and_zero_flag_uses_the_operand_byte_width(self):
        code = function_code([
            ("mov", "$0x100,%rax"), ("andb", "%ah,%al"), ("je", "1004 <probe+0x4>"),
            ("ret", ""), ("lea", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x2,%ecx"), ("rep", "stos %al,(%rdi)"), ("ret", ""),
        ])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), TARGET_PAIR_BYTES)[0], audit.Status.PASS)

    def test_xor_zero_flag_uses_the_high_byte_slice(self):
        code = function_code([
            ("mov", "$0x100,%rax"), ("xorb", "%al,%ah"), ("je", "1008 <probe+0x8>"),
            ("lea", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"), ("mov", "$0x2,%ecx"),
            ("rep", "stos %al,(%rdi)"), ("ret", ""), ("ret", ""),
        ])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), TARGET_PAIR_BYTES)[0], audit.Status.PASS)

    def test_mask_of_unknown_pointer_keeps_both_zero_flag_paths(self):
        code = function_code([
            ("lea", "0x20(%rsp),%rdi"), ("and", "$0x1,%ecx"), ("test", "%ecx,%ecx"),
            ("je", "1007 <probe+0x7>"), ("xor", "%eax,%eax"), ("mov", "$0x2,%ecx"),
            ("rep", "stos %al,(%rdi)"), ("ret", ""),
        ])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", TARGET_STACK_OFFSET), TARGET_PAIR_BYTES)[0], audit.Status.FAIL)

    def test_unconditional_jump_over_wipe_fails(self):
        code = function_code([("jmp", "1005 <probe+0x5>"), ("lea", "0x20(%rsp),%rdi"),
            ("xor", "%eax,%eax"), ("mov", "$0x25,%ecx"), ("rep", "stos %al,(%rdi)"), ("ret", "")])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", 32), 37)[0], audit.Status.FAIL)

    def test_conditional_path_over_wipe_fails(self):
        code = function_code([("test", "%rdx,%rdx"), ("je", "1006 <probe+0x6>"),
            ("lea", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"), ("mov", "$0x25,%ecx"),
            ("rep", "stos %al,(%rdi)"), ("ret", "")])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", 32), 37)[0], audit.Status.FAIL)

    def test_partial_wipes_on_exclusive_paths_do_not_combine(self):
        code = function_code([("test", "%rdx,%rdx"), ("je", "1004 <probe+0x4>"),
            ("movb", "$0x0,0x20(%rsp)"), ("jmp", "1005 <probe+0x5>"),
            ("movb", "$0x0,0x21(%rsp)"), ("ret", "")])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", 32), 2)[0], audit.Status.FAIL)

    def test_wipe_after_return_cannot_cover_normal_exit(self):
        code = function_code([("ret", ""), ("lea", "0x20(%rsp),%rdi"),
            ("xor", "%eax,%eax"), ("mov", "$0x2c,%ecx"), ("rep", "stos %al,(%rdi)"),
            ("call", "2000 <_Unwind_Resume>")])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", 32), 44)[0], audit.Status.FAIL)

    def test_exception_landing_must_execute_wipe(self):
        code = function_code([("call", "2000 <protectedCall>"), ("lea", "0x20(%rsp),%rdi"),
            ("xor", "%eax,%eax"), ("mov", "$0x2c,%ecx"), ("rep", "stos %al,(%rdi)"),
            ("ret", ""), ("lea", "0x20(%rsp),%rdi"), ("xor", "%eax,%eax"),
            ("mov", "$0x2c,%ecx"), ("rep", "stos %al,(%rdi)"), ("call", "2000 <_Unwind_Resume>")])
        code.exception_sites = [(0x1000, 0x1001, 0x1006)]
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", 32), 44)[0], audit.Status.PASS)
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", 32), 44, exit_kind="exception")[0], audit.Status.PASS)
        code.exception_sites = [(0x1000, 0x1001, 0x100a)]
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", 32), 44, exit_kind="exception")[0], audit.Status.FAIL)

    def test_pe_exception_table_supplies_real_landing(self):
        code = function_code([("call", "2000 <protectedCall>"), ("ret", ""), ("call", "2000 <_Unwind_Resume>")])
        audit.attach_exception_tables([code], """ 1000 (rva: 1000): 1000 - 1003
 Flags: UNW_FLAG_EHANDLER
 User data:
 000: ff ff 01 04 00 01 02 00
""")
        self.assertEqual(code.exception_sites, [(0x1000, 0x1001, 0x1002)])

    def test_named_array_binding_ignores_declaration_line_spills(self):
        code = function_code([("push", "%rbx"), ("sub", "$0x80,%rsp"),
            ("movl", "$0xa,0x20(%rsp)"), ("ret", "")])
        audit.attach_local_materials([code], """ <1><10>: Abbrev Number: 1 (DW_TAG_subprogram)
 <11> DW_AT_low_pc : 0x1000
 <12> DW_AT_frame_base : 1 byte block: 9c (DW_OP_call_frame_cfa)
 <2><20>: Abbrev Number: 2 (DW_TAG_variable)
 <21> DW_AT_name : working
 <22> DW_AT_location : 2 byte block: 91 30 (DW_OP_fbreg: -80)
 <1><30>: Abbrev Number: 0
""")
        self.assertEqual(code.local_materials, {"working": audit.Address("rsp", 64)})

    def test_pointer_identity_is_checked_on_each_branch(self):
        code = function_code([("lea", "0x20(%rsp),%rdi"), ("test", "%rdx,%rdx"),
            ("je", "1004 <probe+0x4>"), ("lea", "0x40(%rsp),%rdi"),
            ("xor", "%eax,%eax"), ("mov", "$0x2,%ecx"), ("rep", "stos %al,(%rdi)"), ("ret", "")])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", 32), 2)[0], audit.Status.FAIL)

    def test_unknown_jump_target_is_undetermined(self):
        code = function_code([("jmp", "*%rax"), ("ret", "")])
        self.assertEqual(audit._path_coverage(code, audit.Address("rsp", 32), 1)[0], audit.Status.UNDETERMINED)


class MutationTests(unittest.TestCase):
    def test_each_registered_header_mutation_has_a_unique_site(self):
        root = Path(__file__).resolve().parent.parent
        for name in audit.HEADER_NAMES.values():
            original = (root / name).read_text(encoding="utf-8")
            for mutation in audit.MUTATION_NAMES:
                with self.subTest(header=name, mutation=mutation):
                    changed = audit.mutate_header(original, mutation)
                    if mutation not in {"direct", "scoped", "exception"}:
                        self.assertNotEqual(original, changed)

    def test_unrelated_failure_cannot_validate_a_mutation(self):
        result = audit.CaseResult(audit.Status.FAIL, [], {"audit_completed": True,
            "checks": {"direct": {"status": "fail"}, "generate_working": {"status": "pass"}}})
        self.assertFalse(audit.mutation_detected(result, "generate_working"))
        self.assertTrue(audit.mutation_detected(result, "direct"))

    def test_undetermined_related_check_cannot_validate_a_mutation(self):
        result = audit.CaseResult(audit.Status.FAIL, [], {"audit_completed": True,
            "checks": {"direct": {"status": "fail"}, "generate_working": {"status": "undetermined"}}})
        self.assertFalse(audit.mutation_detected(result, "generate_working"))

    def test_compiler_failure_cannot_validate_a_mutation(self):
        failure = audit.CaseResult(audit.Status.FAIL, ["compile failed"], {})
        baseline = audit.CaseResult(audit.Status.PASS, [], {"audit_completed": True})
        with redirect_stdout(io.StringIO()), tempfile.TemporaryDirectory() as directory, patch.object(audit, "_find_tool", return_value=Path("compiler")), \
            patch.object(audit, "run_case", side_effect=[baseline] + [failure] * len(audit.MUTATION_NAMES)):
            result = audit.main(["--standard", "cpp23", "--optimization", "release", "--backend", "native",
                "--output-dir", directory, "--verify-mutations"])
        self.assertEqual(result, audit.EXIT_FAIL)

    def test_console_encoding_failure_keeps_report_and_exit_status(self):
        class Cp1252Stream(io.StringIO):
            def write(self, text: str) -> int:
                text.encode("cp1252")
                return super().write(text)

        result: audit.CaseResult = audit.CaseResult(
            audit.Status.UNDETERMINED,
            ["GCC/MinGW 版本不在已验证规则集中"],
            {"audit_completed": False},
        )
        with tempfile.TemporaryDirectory() as directory:
            console: Cp1252Stream = Cp1252Stream()
            with redirect_stdout(console), patch.object(audit, "_find_tool", return_value=Path("compiler")), patch.object(
                audit, "run_case", return_value=result
            ):
                exit_code: int = audit.main([
                    "--standard", "cpp23", "--optimization", "release", "--backend", "native",
                    "--output-dir", directory,
                ])

            report: str = (Path(directory) / "report.json").read_text(encoding="utf-8")
            self.assertEqual(exit_code, audit.EXIT_UNDETERMINED)
            self.assertIn("GCC/MinGW 版本不在已验证规则集中", report)
            self.assertIn(r"\u", console.getvalue())


if __name__ == "__main__":
    unittest.main()
