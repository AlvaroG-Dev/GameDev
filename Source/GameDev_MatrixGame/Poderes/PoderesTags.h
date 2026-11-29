// GameplayTags nativas de los poderes.

#pragma once

#include "NativeGameplayTags.h"

namespace PoderesTags
{
	// Identifican cada habilidad
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Poder_Desfase);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Poder_CapaCodigo);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Poder_SaltoFallo);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Poder_Hackeo);

	// Estados que conceden las habilidades mientras están activas
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Estado_EnDesfase);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Estado_EnCapa);

	// Ruido al 100 %: bloquea todos los poderes durante unos segundos
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Estado_Sobrecarga);

	// SetByCaller del GameplayEffect de Ruido
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Dato_Ruido);
}
