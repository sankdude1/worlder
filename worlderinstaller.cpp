#include <iostream>
#include <string>
#include <filesystem>
#include <windows.h>
#include <shlobj.h>  // For getting the desktop path
#include <objbase.h> // For GUIDs
#include <shobjidl.h>  // For IShellLink and IPersistFile

// Define the missing GUIDs manually
const IID IID_IShellLinkA = { 0xA95C9B60, 0xA0F7, 0x11CE, { 0xAA, 0xF6, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } };
const IID IID_IPersistFile = { 0x0000010B, 0x0000, 0x0000, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };

// Function to create a shortcut
void CreateShortcut(const std::string& exePath, const std::string& shortcutPath) {
    // Initialize COM library for shortcut creation
    CoInitialize(NULL);

    IShellLink* pShellLink = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLink, (void**)&pShellLink);

    if (SUCCEEDED(hr)) {
        // Set the path to the executable file
        pShellLink->SetPath(exePath.c_str());

        // Set the working directory (just set it to the folder where the executable is located)
        pShellLink->SetWorkingDirectory(std::filesystem::path(exePath).parent_path().string().c_str());

        // Set the shortcut icon (optional, using the game exe icon)
        pShellLink->SetIconLocation(exePath.c_str(), 0);

        // Query for IPersistFile to save the shortcut
        IPersistFile* pPersistFile = nullptr;
        hr = pShellLink->QueryInterface(IID_IPersistFile, (void**)&pPersistFile);

        if (SUCCEEDED(hr)) {
            // Convert to wide characters for the file system
            WCHAR wShortcutPath[MAX_PATH];
            MultiByteToWideChar(CP_ACP, 0, shortcutPath.c_str(), -1, wShortcutPath, MAX_PATH);

            // Save the shortcut
            pPersistFile->Save(wShortcutPath, TRUE);
            pPersistFile->Release();
        }

        pShellLink->Release();
    }

    // Uninitialize COM
    CoUninitialize();
}

int main() {
    std::string installPath;

    // Declare 'destination' here so it's in scope for both copying the game and creating the shortcut
    std::string gameExe = "worlder.exe";  // Adjust the name based on your exe
    std::filesystem::path destination;    // Declare it here

    // Loop until a valid folder is chosen
    while (true) {
        std::cout << "Enter the folder path where you want to install the game: ";
        std::getline(std::cin, installPath);  // Get folder path from user

        // Check if the folder exists
        if (!std::filesystem::exists(installPath)) {
            std::cout << "Folder does not exist. Creating folder...\n";
            std::filesystem::create_directory(installPath);  // Create the folder if it doesn't exist
        }

        // Set the full destination path for the game executable
        destination = installPath + "/" + gameExe;

        // Check if the file already exists
        if (std::filesystem::exists(destination)) {
            std::cout << "A file named '" << gameExe << "' already exists in the destination folder.\n";
            std::cout << "Do you want to overwrite it? (y/n): ";
            char choice;
            std::cin >> choice;

            if (choice == 'y' || choice == 'Y') {
                // Overwrite the file
                try {
                    std::filesystem::copy(gameExe, destination, std::filesystem::copy_options::overwrite_existing);
                    std::cout << "Game successfully overwritten.\n";
                    break;  // Exit the loop after successful overwrite
                } catch (const std::filesystem::filesystem_error& e) {
                    std::cout << "Error copying the game: " << e.what() << "\n";
                    break;  // Exit after error
                }
            } else {
                // If user cancels, ask for a new folder
                std::cout << "Game installation canceled. Please provide a different folder path.\n";
                continue;  // Continue the loop to ask for a new folder
            }
        } else {
            // No existing file, just copy it
            try {
                std::filesystem::copy(gameExe, destination);
                std::cout << "Game installed successfully to " << destination << "\n";
                break;  // Exit after successful installation
            } catch (const std::filesystem::filesystem_error& e) {
                std::cout << "Error copying the game: " << e.what() << "\n";
                break;  // Exit after error
            }
        }
    }

    // Creating a shortcut on the desktop
    // Get the desktop path
    char desktopPath[MAX_PATH];
    SHGetSpecialFolderPathA(NULL, desktopPath, CSIDL_DESKTOPDIRECTORY, FALSE);

    // Create the full path for the shortcut
    std::string shortcutPath = std::string(desktopPath) + "\\Worlder Shortcut.lnk";

    // Call the function to create a shortcut
    CreateShortcut(destination.string(), shortcutPath);

    std::cout << "Shortcut created on the desktop!" << std::endl;

    return 0;
}