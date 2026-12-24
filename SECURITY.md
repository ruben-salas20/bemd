# Seguridad

`bemd` es un editor local: no abre conexiones de red ni envía datos. Lo más grave que puede hacer es **perder o dañar un documento**, así que eso se trata como un fallo de seguridad.

## Cómo avisar

1. Abre un [aviso privado](https://github.com/ruben-salas20/bemd/security/advisories/new) en GitHub.
2. Si GitHub no te deja, abre una issue que solo diga que necesitas un contacto privado. No cuentes ahí el fallo.

Incluye la versión (`bemd --version` y el commit), los pasos y, si puedes, el archivo más pequeño que lo provoca. Quita antes cualquier dato personal.

## Qué nos interesa

| Zona | Qué debe cumplirse siempre | Qué sería un fallo |
|---|---|---|
| **Pérdida de datos** | Abrir y guardar sin editar deja el archivo idéntico | Un byte cambia sin que lo edites, o se descartan cambios sin preguntar |
| **Guardado atómico** | Se escribe un temporal, se asegura en disco y se renombra. Si algo se interrumpe, queda el archivo anterior entero | Un archivo a medias, permisos cambiados o un enlace simbólico sustituido |
| **Frontera con C** | `bemd_app/c/` recibe punteros y longitudes ya comprobados, y las estructuras coinciden en los dos lados | Lectura o escritura fuera de límites, memoria usada tras liberarse o un cierre inesperado al abrir un documento |
| **Contenido del documento** | Un documento nunca ejecuta nada, y sus enlaces solo se abren si los pulsas | Un `.md` o un PNG que ejecuta código o abre algo por su cuenta |

Los fallos de SDL3, Pango, Cairo o Blood se avisan a sus proyectos. Si `bemd` los hace más fáciles de aprovechar, avísanos también.

## Versiones con soporte

Solo la última versión de `main`.
