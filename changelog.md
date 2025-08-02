Version: 12-07-2025_1 Alpha 
Changes:
- Added command line arguments to application specification.  
- Logger and print UUID now.  

-------------------------

Version: 09-07-2025_1 Alpha 
Changes:
- Removed Assimp.  
- Renderpass and pipeline oversight fix.  
- Assetmanager oversights fix.
- Can now load extra files from Asset Manager for asset importing. Asset manager checks asset pack, then gets from file if it does not exist.
- Importer should take FileStream instead of getting path and having to manually load data to memory.

-------------------------


Version: 30-06-2025_1 Alpha 
Changes:
- FileStream with offset restriction.  

-------------------------

Version: 24-06-2025_1 Alpha 
Changes:
- Initial OpenGL support and Renderer api stabilization. 

-------------------------

Version: 22-06-2025_1 Alpha 
Changes:
- Initial Android support. 

-------------------------

Version: 18-06-2025_2 Alpha 
Changes:
- Removed dynamic rendering (for compatibility reasons).
- Noticed "that one" synchronization issue in swapchain.

-------------------------

Version: 18-06-2025_1 Alpha 
Changes:
- Fixed an syncronization issue in swapchain. One still remaining. 
- Directory architecture change.

-------------------------

Version: 22-05-2025_1 Alpha 
Changes:
- Proper image loading with layers(ex. cubemaps) and mips. Also fixed generating mips for image with multiple layers. 

-------------------------

Version: 15-05-2025_1 Alpha 
Changes:
- Assimp importer. 
- Rewriten SetLayout funciton in vulkan image. 

-------------------------

Version: 13-05-2025_1 Alpha 
Changes:
- Initial KTX texture support and general overhaul on Texture Image generation. 
- 𝓁𝒾𝓁 work on PBR scene renderer.
- cant remember the rest.

-------------------------

Version: 04-05-2025_1 Alpha 
Changes:
- Renamed some cmake functions to avoid name overlap 

-------------------------

Version: 06-04-2025_2 Alpha 
Changes:
- Initial material system 

-------------------------

Version: 02-04-2025_2 Alpha 
Changes:
- Fixed some oversights 

-------------------------

Version: 02-04-2025_1 Alpha 
Changes:
- Fixed incorrect swapchain creation on both wayland and x11
- Removed unnecessary application flags  

