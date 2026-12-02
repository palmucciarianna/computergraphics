TEMPLATE COMPUTER GRAPHICS - VISUAL STUDIO 2022

Il template contiene direttamente dependencies_GL_GLFW con header, sorgenti, librerie e DLL.
NON usa dependencies_payload.zip, non richiede estrazione manuale o ripristino PowerShell.

Configurazioni: Debug x64 e Release x64.
In C/C++ > Generale > Directory di inclusione aggiuntive sono inclusi:
  $(ProjectDir)include
  $(ProjectDir)
  $(ProjectDir)src
  $(ProjectDir)dependencies_GL_GLFW\include
  $(ProjectDir)dependencies_GL_GLFW\ImGui

Le DLL Assimp sono incluse nella cartella dependencies_GL_GLFW\bin e vengono
copiate nella directory di output da un evento post-build già configurato.

GLM non è inclusa: installare in ogni nuovo progetto tramite la Console NuGet:
  Install-Package glm

Nota: i modelli .vstemplate di Visual Studio possono comportarsi diversamente con
file binari. Dopo la creazione di un nuovo progetto, verificare la presenza
di dependencies_GL_GLFW\include, lib, bin e ImGui prima della compilazione.
