// GameplayTags nativas de los poderes.

#include "Poderes/PoderesTags.h"

namespace PoderesTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Poder_Desfase, "Poder.Desfase", "Habilidad Desfase (tiempo bala)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Poder_CapaCodigo, "Poder.CapaCodigo", "Habilidad capa Codigo");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Poder_SaltoFallo, "Poder.SaltoFallo", "Habilidad salto de fallo");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Poder_Hackeo, "Poder.Hackeo", "Habilidad hackeo de un objeto");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Estado_EnDesfase, "Estado.EnDesfase", "El jugador esta en Desfase");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Estado_EnCapa, "Estado.EnCapa", "El jugador esta en la capa Codigo");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Estado_Sobrecarga, "Estado.Sobrecarga", "Ruido al maximo: poderes bloqueados");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Dato_Ruido, "Dato.Ruido", "Cantidad de Ruido que suma un GameplayEffect");
}
