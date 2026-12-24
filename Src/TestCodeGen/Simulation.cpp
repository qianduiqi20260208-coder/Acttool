
#include "Simulation.h"
#include "Logger.h"
#include "ecs_model.h"

#ifdef __linux__
__attribute__((visibility("default")))void SACSCEcsEntryPoint(EcsDatastructure* datastructure);
#endif

#ifndef __linux__
#define LOAD_DLL 1
#include "LoadLibray.h"
#else
#define LOAD_DLL 0
#endif

#if LOAD_DLL
void* pDll = nullptr;

typedef void(*SACSCEntryPointFunc)(ecs_S*);
SACSCEntryPointFunc pSACSCEntryPoint = nullptr;
#endif
ecs_S* s_sacsc;

struct IN_Value
{

};

CSI_Bool Simulation::initialise()
{
#if LOAD_DLL
    //加载库
    pDll = loadLibrary("ecs.dll");

	if (!pDll) {
		LOG_ERROR("%s","load library fail!");
		return FALSE;
	}

	pSACSCEntryPoint = getFunction<SACSCEntryPointFunc>(pDll,"SACSCEcsPoint"); //获取函数

	if (!pSACSCEntryPoint) {
		LOG_ERROR("%s","get function fail!");
		return FALSE;
	}
#endif

    s_sacsc = new ecs_S;
	s_sacsc->output.out_torque_f4 = (float*)malloc(2 * sizeof(float));
	s_sacsc->output.out_slat_pos_f8 = (double**)malloc(2 * sizeof(double*));
	for (int i=0; i < %1; i++){
		s_sacsc->output.out_slat_pos_f8[i] = (double*)(malloc( %1 * sizeof(double)));
	}


#if LOAD_DLL
	pSACSCEntryPoint(s_sacsc);
#else
	SACSCEntryPoint(s_sacsc);
#endif

	m_Inputs->NPD()->startAllPeriodics();
	m_Outputs->NPD()->startAllPeriodics();
	return TRUE;
}

CSI_Bool Simulation::update(CSI_State aState, CSI_Float)
{
	CSI_Bool lResult = TRUE;

	if ( aState == CSI_State_Running )
	{

		IN_Value input_Value;
		CSI_UInt32 aDataLength = 0;


		#if LOAD_DLL
			pSACSCEntryPoint(s_sacsc);
		#else
			SACSCEntryPoint(s_sacsc);
		#endif

		m_Outputs->NPD()->Out->out_angle->setValue(s_sacsc->output.out_angle); 
		m_Outputs->NPD()->Out->out_time->setValue(s_sacsc->output.out_time); 
		m_Outputs->NPD()->Out->out_static1->setArray(s_sacsc->output.out_static1, 4); 
		m_Outputs->NPD()->Out->out_static2->setArray(s_sacsc->output.out_static2, 10); 
		m_Outputs->NPD()->Out->out_torque_f4->setArray(s_sacsc->output.out_torque_f4, %1); 
		m_Outputs->NPD()->Out->out_slat_pos_f8->setArray(s_sacsc->output.out_slat_pos_f8, %1 * %1); 
	}
	else if ( aState == CSI_State_Paused )
	{

	}

	return lResult;
}

CSI_Bool Simulation::shutdown()
{
#if LOAD_DLL
	unloadLibrary(pDll);
#endif
	free(s_sacsc->output.out_torque_f4); 
	for (int i=0; i < %1; i++){
		free(s_sacsc->output.out_slat_pos_f8[i]);
	}
	free(s_sacsc->output.out_slat_pos_f8); 

	delete s_sacsc;
	return true;
}

CSI_Bool Simulation::save(CSI_ParticipantHandle aParticipantHandle)
{
	return TRUE;
}

CSI_Bool Simulation::restore(CSI_ParticipantHandle aParticipantHandle)
{
	return TRUE;
}