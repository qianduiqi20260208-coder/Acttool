#pragma once

#include "codegen_global.h"
#include <qstring.h>	
#include <qhash.h>
/*
Description:根据传入的excel路径，自己选择生成文件的路径，在指定的路径下生成.cpp文件
Parameter:
@excel_file_path 需要读取excel的路径
*/
extern "C" {
	CODEGEN_EXPORT void process_excel(QString excel_file_path);
}

typedef QString FunctionEntryPoint;
typedef QString DynamicLibrary;
typedef QString ParameterStructType;

typedef QString ParameterStructName;

typedef QString FunctionEntryPointName;

typedef QString HeaderName;
typedef QString Model;

struct ModelInfo
{
	FunctionEntryPoint linux_entry_fuction;

	FunctionEntryPoint win_entry_fuction_name;

	DynamicLibrary windowsLib;

	ParameterStructType outside;
	ParameterStructType input_type;
	ParameterStructType output_type;

	ParameterStructName input_name;
	ParameterStructName output_name;
	HeaderName header_name;
};

QHash<Model, ModelInfo> modelMap = {
	{
		"aero",
		ModelInfo{
			FunctionEntryPoint("void SACSCAerodynamicsEntryPoint(ComacDataStructure_S*);"),
			FunctionEntryPoint("SACSCAerodynamicsEntryPoint"),
			DynamicLibrary("SACSCAerodynamics.dll"),
			ParameterStructType("ComacDataStructure_S"),
			ParameterStructType("input_aero_S*"),
			ParameterStructType("output_aero_S*"),
			ParameterStructName("input_aero"),
			ParameterStructName("output_aero"),
			HeaderName("std_04_dll.h")
		}
	},
	{
		"ground",
		ModelInfo{
			FunctionEntryPoint("void SACSCGroundHandlingEntryPoint(ComacDataStructure_S*);"),
			FunctionEntryPoint("SACSCGroundHandlingEntryPoint"),
			DynamicLibrary("SACSCGroundHandling.dll"),
			ParameterStructType("ComacDataStructure_S"),
			ParameterStructType("input_ground_S*"),
			ParameterStructType("output_ground_S*"),
			ParameterStructName("input_ground"),
			ParameterStructName("output_ground"),
			HeaderName("std_04_dll.h")
		}
	},
	{
		"weight",
		ModelInfo{
			FunctionEntryPoint("void SACSCWeightBalanceEntryPoint(ComacDataStructure_S*);"),
			FunctionEntryPoint("SACSCWeightBalanceEntryPoint"),
			DynamicLibrary("SACSCWeightBalance.dll"),
			ParameterStructType("ComacDataStructure_S"),
			ParameterStructType("input_weight_S*"),
			ParameterStructType("ouput_weight_S*"),
			ParameterStructName("input_weight"),
			ParameterStructName("output_weight"),
			HeaderName("std_04_dll.h")
		}
	},
	{
		"ecs",
		ModelInfo{
			FunctionEntryPoint("void SACSCEcsEntryPoint(sacscecs_S*);"),
			FunctionEntryPoint("SACSCEcsEntryPoint"),
			DynamicLibrary("SACSCEcs.dll"),
			ParameterStructType("sacscecs_S"),
			ParameterStructType("input_ecs_S"),
			ParameterStructType("output_ecs_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCEcs.h")
		}
	},
	{
		"electric",
		ModelInfo{
			FunctionEntryPoint("void SACSCElectricEntryPoint(sacscelectric_S*);"),
			FunctionEntryPoint("SACSCElectricEntryPoint"),
			DynamicLibrary("SACSCElectric.dll"),
			ParameterStructType("sacscelectric_S"),
			ParameterStructType("input_electric_S"),
			ParameterStructType("output_electric_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCElectric.h")
		}
	},
	{
		"fire",
		ModelInfo{
			FunctionEntryPoint("void SACSCFireEntryPoint(sacscfire_S*);"),
			FunctionEntryPoint("SACSCFireEntryPoint"),
			DynamicLibrary("SACSCFire.dll"),
			ParameterStructType("sacscfire_S"),
			ParameterStructType("input_fire_S"),
			ParameterStructType("output_fire_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCFire.h")
		}
	},
	{
		"stallwarning",
		ModelInfo{
			FunctionEntryPoint("void SACSCStallwarningEntryPoint(sacscstallwarningcomputer_S*);"),
			FunctionEntryPoint("SACSCStallWarningComputerEntryPoint"),
			DynamicLibrary("SACSCStallWarningComputer.dll"),
			ParameterStructType("sacscstallwarningcomputer_S"),
			ParameterStructType("input_stallWarningcomputer_S"),
			ParameterStructType("output_stallWarningcomputer_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCStallWarningComputer.h")
		}
	},
	{
		"flaps",
		ModelInfo{
			FunctionEntryPoint("void SACSCFlapsSlatsEntryPoint(sacscflaps_S*);"),
			FunctionEntryPoint("SACSCFlapsSlatsEntryPoint"),
			DynamicLibrary(""),
			ParameterStructType("sacscflaps_S"),
			ParameterStructType("input_flap_S"),
			ParameterStructType("output_flap_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCFlap.h")
		}
	},
	{
		"fuel",
		ModelInfo{
			FunctionEntryPoint("void SACSCFuelEntryPoint(sacscfuel_S*);"),
			FunctionEntryPoint("SACSCFuelEntryPoint"),
			DynamicLibrary("SACSCFlapsSlats.dll"),
			ParameterStructType("sacscfuel_S"),
			ParameterStructType("input_fuel_S"),
			ParameterStructType("output_fuel_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCFuel.h")
		}
	},
	{
		"hydraulic",
		ModelInfo{
			FunctionEntryPoint("void SACSCHydrauicsEntryPoint(sacschydraulics_S*);"),
			FunctionEntryPoint("SACSCHydrauicsEntryPoint"),
			DynamicLibrary("SACSCHydrauics.dll"),
			ParameterStructType("sacschydraulic_S"),
			ParameterStructType("input_hydraulic_S"),
			ParameterStructType("output_hydraulic_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCHydraulics.h")
		}
	},
	{
		"ice",
		ModelInfo{
			FunctionEntryPoint("void SACSCIceAndRainEntryPoint(sacscicdandrain_S*);"),
			FunctionEntryPoint("SACSCIceAndRainEntryPoint"),
			DynamicLibrary("SACSCIceAndRain.dll"),
			ParameterStructType("sacscicdandrain_S"),
			ParameterStructType("input_ice_and_rain_S"),
			ParameterStructType("output_ice_and_rain_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCIceAndRain.h")
		}
	},
	{
		"brake",
		ModelInfo{
			FunctionEntryPoint("void SACSCBrakesEntryPoint(sacscbrake_S*);"),
			FunctionEntryPoint("SACSCBrakesEntryPoint"),
			DynamicLibrary("SACSCBrakes.dll"),
			ParameterStructType("sacscbrakes_S"),
			ParameterStructType("input_brake_S"),
			ParameterStructType("output_brake_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCBrake.h")
		}
	},
	{
		"landing",
		ModelInfo{
			FunctionEntryPoint("void SACSCLandingGearEntryPoint(sacsclandinggear_S*);"),
			FunctionEntryPoint("SACSCLandingGearEntryPoint"),
			DynamicLibrary("SACSCLandingGear.dll"),
			ParameterStructType("sacsclandinggear_S"),
			ParameterStructType("input_landinggear_S"),
			ParameterStructType("output_landinggear_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCLandingGear.h")
		}
	},
	{
		"steer",
		ModelInfo{
			FunctionEntryPoint("void SACSCSteeringEntryPoint(sacscsteer_S*);"),
			FunctionEntryPoint("SACSCSteeringEntryPoint"),
			DynamicLibrary("SACSCSteering.dll"),
			ParameterStructType("sacscsteer_S"),
			ParameterStructType("input_steer_S"),
			ParameterStructType("output_steer_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCSteer.h")
		}
	},
	{
		"oxygen",
		ModelInfo{
			FunctionEntryPoint("void SACSCOxygenEntryPoint(sacscoxygen_S*);"),
			FunctionEntryPoint("SACSCOxygenEntryPoint"),
			DynamicLibrary("SACSCOxygen.dll"),
			ParameterStructType("sacscoxygen_S"),
			ParameterStructType("input_oxygen_S"),
			ParameterStructType("output_oxygen_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCOxygen.h")
		}
	},
	{
		"apu",
		ModelInfo{
			FunctionEntryPoint("void SACSCApuEntryPoint(sacscapu_S*);"),
			FunctionEntryPoint("SACSCApuEntryPoint"),
			DynamicLibrary("SACSCApu.dll"),
			ParameterStructType("sacscapu_S"),
			ParameterStructType("input_apu_S"),
			ParameterStructType("output_apu_S"),
			ParameterStructName("input"),
			ParameterStructName("output"),
			HeaderName("SACSCApu.h")
		}
	}
};
