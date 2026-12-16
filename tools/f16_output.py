"""Resolve F-16C assets while retaining the existing shared Core resource paths."""
from pathlib import Path

CORE = Path(__file__).resolve().parent.parent
ADDON = CORE.parent / "ISA F-16C"
AIRCRAFT_FOLDERS = ("Assets/Vehicles/Planes/F16C/", "Prefabs/Vehicles/Planes/F16C/")
SHARED = {
    "Assets/Vehicles/Planes/F16C/Data/Exhaust_BCR",
    "Assets/Vehicles/Planes/F16C/Data/Exhaust_NMO",
    "Assets/Vehicles/Planes/F16C/Data/F16C_Detail_BCR",
    "Assets/Vehicles/Planes/F16C/Data/F16C_Detail_NMO",
    "Assets/Vehicles/Planes/F16C/Data/F16C_Glass_A",
    "Assets/Vehicles/Planes/F16C/Data/F16C_Glass_BCR",
    "Assets/Vehicles/Planes/F16C/Data/ISA_FC_Exhaust",
    "Assets/Vehicles/Planes/F16C/Data/ISA_FC_F16Detail",
    "Assets/Vehicles/Planes/F16C/Data/ISA_FC_F16Glass",
    "Assets/Vehicles/Planes/F16C/Data/ISA_FC_F16Screen",
    "Assets/Vehicles/Planes/F16C/Data/ISA_FC_F16Seal",
    "Assets/Vehicles/Planes/F16C/F16C_Tank300",
    "Assets/Vehicles/Planes/F16C/F16C_Tank370",
    "Prefabs/Vehicles/Planes/F16C/ISA_FC_F16C_Tank300",
    "Prefabs/Vehicles/Planes/F16C/ISA_FC_F16C_Tank370",
}


def f16_path(relative):
    relative = Path(relative).as_posix()
    stem = Path(relative.removesuffix(".meta")).with_suffix("").as_posix()
    if relative.startswith(AIRCRAFT_FOLDERS) and stem not in SHARED:
        if not (ADDON / "addon.gproj").is_file():
            raise FileNotFoundError("The adjacent ISA F-16C addon is required for aircraft exports")
        return ADDON / relative
    return CORE / relative
