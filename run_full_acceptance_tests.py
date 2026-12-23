#!/usr/bin/env python3
"""HSBD repeatable menu/function acceptance tests.
Run from this folder: python run_full_acceptance_tests.py
Each case gets a fresh temporary copy of the demo .dat files.
"""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="hsbd_build_") as td:
    EXE = Path(td) / ("HSBD_test.exe" if os.name == "nt" else "HSBD_test")
    build = subprocess.run(
        ["gcc", "-std=c99", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
         str(ROOT / "main.c"), str(ROOT / "Member1" / "member1.c"), str(ROOT / "Member2" / "member2.c"), str(ROOT / "Member3" / "member3.c"), "-lm", "-o", str(EXE)],
        capture_output=True, text=True, cwd=ROOT,
    )
    if build.returncode:
        raise SystemExit("BUILD FAIL\n" + build.stdout + build.stderr)

    cases = {
        "Main menu exit": ("0\n", ["Thank you! Stay healthy."]),
        "Admin lists, report and settings": (
            "9\nHSBD-ADMIN\nHSBD@2026\n8\n\n9\n\n10\n\n11\n0\n\n0\n\n0\n",
            ["Dhaka Medical College Hospital", "Dr. Esfar Jamil Joy", "REPORT BY DISTRICT", "TOTAL"]),
        "Admin add hospital name 0 cancels to Admin Panel": (
            "9\nHSBD-ADMIN\nHSBD@2026\n1\n0\n\n0\n0\n", ["Add hospital", "ADMIN PANEL", "Thank you! Stay healthy."]),
        "Admin delete hospital ID 0 does not delete": (
            "9\nHSBD-ADMIN\nHSBD@2026\n3\n0\n\n0\n0\n", ["Hospital ID to delete (0 = Back)", "ADMIN PANEL", "Thank you! Stay healthy."]),
        "Donor registration name 0 returns to Donor Menu": (
            "8\n1\n0\n0\n0\n", ["Name (0 = Back)", "BLOOD DONOR / BLOOD BANK", "Thank you! Stay healthy."]),
        "Hospital specialization picker 0 cancels add instead of saving": (
            "9\nHSBD-ADMIN\nHSBD@2026\n1\nCancelled Hospital\n1\n1\n1\n01911112223\nHospPass\n0\n\n0\n0\n", ["Current specializations", "Back / Cancel", "ADMIN PANEL", "Thank you! Stay healthy."]),
        "Admin add hospital": (
            "9\nHSBD-ADMIN\nHSBD@2026\n1\nAudit Hospital\n1\n1\n1\n01911112222\nHospPass\n9\n1\n\n0\n\n0\n",
            ["Hospital saved with ID 21"]),
        "Admin add doctor": (
            "9\nHSBD-ADMIN\nHSBD@2026\n4\nAudit Doctor\nBMDC-AUDIT-1\nDocPass\n2\n1\n500\n1\n\n0\n\n0\n",
            ["Doctor saved with ID 21"]),
        "Admin edit hospital": (
            "9\nHSBD-ADMIN\nHSBD@2026\n2\n1\n01999990000\n2\n9\n\n0\n", ["Hospital updated."]),
        "Admin verify doctor": (
            "9\nHSBD-ADMIN\nHSBD@2026\n4\nUnverified Doc\nBMDC-UNV-1\nPass123\n2\n1\n500\n2\n\n6\n2\n11\n\n9\n\n0\n\n0\n",
            ["Doctor saved with ID 21", "Doctor verified."]),
        "Admin delete doctor": (
            "9\nHSBD-ADMIN\nHSBD@2026\n4\nTemp Doctor\nBMDC-TEMP-1\nPass123\n2\n1\n500\n1\n\n5\n11\n1\n\n0\n\n0\n", ["Doctor removed."]),
        "Admin delete hospital": (
            "9\nHSBD-ADMIN\nHSBD@2026\n3\n6\n1\n\n0\n\n0\n", ["Hospital deleted."]),
        "Admin add blood bank": (
            "9\nHSBD-ADMIN\nHSBD@2026\n7\nAudit Bank\n1\n01922223333\nBankPass\n\n0\n\n0\n", ["Blood bank saved with ID 21"]),
        "Admin blocked hospital delete": (
            "9\nHSBD-ADMIN\nHSBD@2026\n3\n3\n\n0\n\n0\n", ["Blocked: doctors are linked to this hospital."]),
        "Admin duplicate hospital guard": (
            "9\nHSBD-ADMIN\nHSBD@2026\n1\nDhaka Medical College Hospital\n3\n1\n1\n01912345678\nPass\n0\n\n0\n\n0\n", ["Duplicate hospital. Not saved."]),
        "Admin change settings": (
            "9\nHSBD-ADMIN\nHSBD@2026\n11\n1\n30\n30\n20\n20\n\n2\n48\n\n3\n90\n\n0\n\n0\n", ["Settings saved."]),
        "Admin change password": (
            "9\nHSBD-ADMIN\nHSBD@2026\n12\nNewAdmin123\nNewAdmin123\n\n0\n\n0\n", ["Admin password changed."]),
        "Patient login and history": (
            "5\n1\n01830000001\n2468\n\n2\n\n0\n\n0\n", ["Welcome, Aminul Islam", "No consultations yet."]),
        "Patient registration": (
            "5\n2\n01912345678\nNew Patient\n1234\n\n0\n\n0\n", ["Registration complete."]),
        "Patient registration field 0 returns to patient access": (
            "5\n2\n0\n0\n0\n", ["New registration", "MAIN MENU", "Thank you! Stay healthy."]),
        "Booking doctor-list 0 returns to specialization": (
            "5\n1\n01830000001\n2468\n\n1\n2\n0\n0\n0\n", ["Available doctors - Cardiology", "Specialization:", "ONLINE CONSULTATION", "MAIN MENU"]),
        "Booking slot 0 returns to doctor list": (
            "5\n1\n01830000001\n2468\n\n1\n2\n1\n0\n0\n0\n0\n", ["Free slots for", "Available doctors - Cardiology", "Specialization:", "ONLINE CONSULTATION", "MAIN MENU"]),
        "Patient booking, doctor consultation and history": (
            "5\n1\n01830000001\n2468\n\n1\n2\n1\n1\nRoutine checkup\n\n0\n\n7\nHSBD-DOC-001\nDoc@2026\n2\n1\nGeneral advice\nReview completed\n\n0\n\n5\n1\n01830000001\n2468\n\n2\n\n0\n\n0\n",
            ["Appointment confirmed.", "Consultation record saved.", "Completed", "General advice"]),
        "Doctor pending appointment list": (
            "7\nHSBD-DOC-001\nDoc@2026\n1\n\n0\n\n0\n", ["DOCTOR MENU: Dr. Esfar Jamil Joy", "None."]),
        "Referral specialization 0 returns to facility selection": (
            "7\nHSBD-DOC-002\nDoc@2026\n3\nPatient X\n35\n2\n0\n0\n0\n", ["Required specialization", "Required facility", "DOCTOR MENU", "MAIN MENU"]),
        "Doctor referral": (
            "7\nHSBD-DOC-002\nDoc@2026\n3\nPatient X\n35\n6\n1\nNeed specialist care\n1\n\n0\n\n0\n", ["REFERRAL SLIP", "Patient     : Patient X"]),
        "Hospital staff update and show info": (
            "6\n1\nHosp@2026\n1\n10\n5\n4\n2\n100\n50\n1\n1\n\n3\n\n0\n\n0\n", ["Update saved", "Dhaka Medical College Hospital"]),
        "Hospital staff referral": (
            "6\n3\nHosp@2026\n2\nPatient Y\n30\n1\n3\nNeed specialist\n1\n\n0\n\n0\n", ["REFERRAL SLIP", "Patient     : Patient Y"]),
        "Donor district 0 returns to blood group": (
            "8\n1\nBack Test Donor\n1\n0\n0\n\n0\n0\n", ["Your district:", "Blood group:", "BLOOD DONOR / BLOOD BANK", "Thank you! Stay healthy."]),
        "Donor mobile 0 returns to district picker": (
            "8\n1\nBack Test Donor\n1\n1\n0\n0\n0\n\n0\n0\n", ["Your district:", "Mobile number (0 = Back)", "Blood group:", "Thank you! Stay healthy."]),
        "Donor registration": (
            "8\n1\nAudit Donor\n1\n1\n01933334444\n200\n\n0\n\n0\n", ["Thank you! You are registered"]),
        "Donor availability update": (
            "8\n2\n01710001001\n2\n\n0\n\n0\n", ["You are now Not available."]),
        "Donor donation date update": (
            "8\n2\n01710001001\n1\n\n0\n\n0\n", ["You are hidden from search"]),
        "Blood bank stock update": (
            "8\n3\n1\nBank@2026\n1\n25\n\n0\n\n0\n", ["Stock updated."]),
        "Emergency district search": (
            "2\n1\n1\n1\n\n0\n", ["EMERGENCY HELP", "Nearest hospitals"]),
        "Emergency coordinate search": (
            "2\n2\n2\n23.81\n90.41\n\n0\n", ["EMERGENCY HELP", "Nearest hospitals"]),
        "Hospital finder and rating": (
            "3\n1\n1\n1\n1\n1\n5\n\n0\n", ["FIND BEST HOSPITAL", "Thank you for your rating."]),
        "Blood bank and donor search": (
            "4\n1\n1\n\n0\n0\n", ["SEARCH BLOOD BANK", "HSBD Blood Bank"]),
        "AI-only Qwen2.5 local inference notice": (
            "1\n0\n0\n", ["Qwen2.5 local inference", "Thank you! Stay healthy."]),
        "Back from emergency menu": ("2\n0\n0\n", ["EMERGENCY HELP", "MAIN MENU", "Thank you! Stay healthy."]),
        "Back from hospital finder": ("3\n0\n0\n", ["FIND BEST HOSPITAL", "MAIN MENU", "Thank you! Stay healthy."]),
        "Back from blood search": ("4\n0\n0\n", ["SEARCH BLOOD BANK", "MAIN MENU", "Thank you! Stay healthy."]),
        "Back from patient login": ("5\n0\n0\n", ["1. Login", "MAIN MENU", "Thank you! Stay healthy."]),
        "Back from hospital login": ("6\n0\n0\n", ["Hospital ID", "MAIN MENU", "Thank you! Stay healthy."]),
        "Back from doctor login": ("7\n0\n0\n", ["BMDC registration number", "MAIN MENU", "Thank you! Stay healthy."]),
        "Back from donor menu": ("8\n0\n0\n", ["BLOOD DONOR / BLOOD BANK", "MAIN MENU", "Thank you! Stay healthy."]),
        "Back from admin login": ("9\n0\n0\n", ["Admin ID", "MAIN MENU", "Thank you! Stay healthy."]),
        "Emergency district 0 returns to location method": (
            "2\n1\n1\n0\n0\n0\n0\n", ["Your location:", "Select your district:", "EMERGENCY HELP", "Thank you! Stay healthy."]),
        "Hospital finder district 0 returns to location method": (
            "3\n1\n1\n1\n0\n0\n0\n0\n0\n", ["Your location:", "Select your district:", "Required specialization", "Thank you! Stay healthy."]),
        "Emergency coordinate 0 returns to location method": (
            "2\n1\n2\n0\n0\n0\n0\n", ["Your location:", "Latitude (0 = Back)", "EMERGENCY HELP", "Thank you! Stay healthy."]),
        "Back from emergency location menu to emergency type": ("2\n1\n0\n0\n0\n", ["Your location:", "EMERGENCY HELP", "Thank you! Stay healthy."]),
        "Back from district picker to emergency type": ("2\n1\n1\n0\n0\n0\n0\n", ["Select your district:", "EMERGENCY HELP", "Thank you! Stay healthy."]),
        "Back from coordinate entry to emergency type": ("2\n1\n2\n0\n0\n0\n0\n", ["Latitude (0 = Back)", "EMERGENCY HELP", "Thank you! Stay healthy."]),
        "Back from blood group picker": ("4\n0\n0\n", ["Blood group:", "MAIN MENU", "Thank you! Stay healthy."]),
        "Back from blood district picker to blood group": ("4\n1\n0\n0\n0\n", ["Select district:", "Blood group:", "Thank you! Stay healthy."]),
        "Back from hospital location to specialization": ("3\n1\n1\n0\n0\n0\n0\n", ["Returning to specialization selection...", "Required specialization", "Thank you! Stay healthy."]),
        "Back from hospital district picker to specialization": ("3\n1\n1\n1\n0\n0\n0\n0\n0\n", ["Select your district:", "Returning to specialization selection...", "Thank you! Stay healthy."]),
        "Back from hospital results to specialization": ("3\n1\n1\n1\n1\n0\n0\n0\n0\n", ["Select a hospital number for details (0 = Back)", "Required specialization", "Thank you! Stay healthy."]),
    }

    data_files = list(ROOT.glob("*.dat"))
    failures = []
    for name, (user_input, expected) in cases.items():
        with tempfile.TemporaryDirectory(prefix="hsbd_case_") as td:
            work = Path(td)
            for source in data_files:
                shutil.copy2(source, work / source.name)
            run = subprocess.run(
                [str(EXE)], input=user_input, text=True, capture_output=True,
                cwd=work, env={**os.environ, "TERM": "xterm"}, timeout=10,
            )
            output = run.stdout + run.stderr
            missing = [item for item in expected if item not in output]
            if run.returncode != 0 or missing:
                failures.append((name, run.returncode, missing, output[-1500:]))
                print("FAIL - " + name)
            else:
                print("PASS - " + name)

    # Locality regressions: a selected district must not show distant hospitals.
    locality_cases = {
        "Chattogram local hospital only": ("3\n1\n1\n1\n10\n0\n\n0\n0\n", "Chattogram Medical College Hospital"),
        "Rajshahi has no remote-district fallback": ("3\n1\n1\n1\n12\n0\n\n0\n0\n", "No hospital data found."),
    }
    for name, (user_input, required_text) in locality_cases.items():
        with tempfile.TemporaryDirectory(prefix="hsbd_locality_") as td:
            work = Path(td)
            for source in data_files:
                shutil.copy2(source, work / source.name)
            run = subprocess.run(
                [str(EXE)], input=user_input, text=True, capture_output=True,
                cwd=work, env={**os.environ, "TERM": "xterm"}, timeout=10,
            )
            output = run.stdout + run.stderr
            wrong_remote = "Dhaka Medical College Hospital" in output or "Mymensingh Medical College Hospital" in output
            if run.returncode != 0 or required_text not in output or wrong_remote:
                failures.append((name, run.returncode, [required_text] if required_text not in output else [], output[-1500:]))
                print("FAIL - " + name)
            else:
                print("PASS - " + name)

    total_cases = len(cases) + len(locality_cases)
    print(f"\nRESULT: {total_cases-len(failures)}/{total_cases} acceptance flows passed")
    if failures:
        for name, code, missing, tail in failures:
            print(f"\n{name}: exit={code}; missing={missing}\n{tail}")
        raise SystemExit(1)
    print("PASS - GCC strict build (-Werror)")
