#include <iostream>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <string>
#include <vector>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace fs = std::filesystem;

// ============================================================
// 🧙‍♂️ UTILITAIRES
// ============================================================

void log(const std::string &msg, bool verbose = true) {
    if (verbose) std::cout << msg << std::endl;
}

void create_gitignore(const fs::path &destDir) {
    fs::path gitignore = destDir / ".gitignore";
    if (fs::exists(gitignore)) return;
    std::ofstream file(gitignore);
    file << "# Ignore build directories and temp files\n";
    file << "build/\n";
    file << "*.tmp\n";
    file << "*.log\n";
    file << "*.zip\n";
    file << "*.exe\n";
    file << "*.obj\n";
    file << "*.pdb\n";
    file.close();
}

void generate_readme(const fs::path &destDir, const std::vector<fs::path> &filesCopied) {
    fs::path readme = destDir / "README.txt";
    std::ofstream out(readme);
    out << "==============================\n";
    out << " Rogue Pack Backup Summary\n";
    out << "==============================\n\n";
    out << "Date : ";

    auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    out << std::ctime(&now) << "\n";
    out << "Fichiers copiés :\n";

    for (auto &f : filesCopied)
        out << " - " << f.filename().string() << "\n";

    out.close();
}

void copy_files(const fs::path &srcDir, const fs::path &destDir, bool verbose, std::vector<fs::path> &filesCopied) {
    if (!fs::exists(srcDir)) {
        throw std::runtime_error("Le dossier source n'existe pas : " + srcDir.string());
    }
    fs::create_directories(destDir);

    for (auto &entry : fs::recursive_directory_iterator(srcDir)) {
        if (entry.is_regular_file()) {
            fs::path relPath = fs::relative(entry.path(), srcDir);
            fs::path destPath = destDir / relPath;
            fs::create_directories(destPath.parent_path());
            fs::copy_file(entry.path(), destPath, fs::copy_options::overwrite_existing);
            filesCopied.push_back(relPath);
            log("📄 Copié : " + relPath.string(), verbose);
        }
    }
}

void create_zip(const fs::path &destDir) {
#ifdef _WIN32
    std::string zipCmd = "powershell Compress-Archive -Path \"" + destDir.string() + "\\*\" -DestinationPath \"" +
                         destDir.string() + ".zip\" -Force";
#else
    std::string zipCmd = "zip -r \"" + destDir.string() + ".zip\" \"" + destDir.string() + "\"";
#endif
    std::cout << "🗜️  Création de l’archive ZIP..." << std::endl;
    std::system(zipCmd.c_str());
}

void init_git_repo(const fs::path &destDir) {
    std::string cdCmd = "cd \"" + destDir.string() + "\" && ";
    if (!fs::exists(destDir / ".git")) {
        std::cout << "🌀 Initialisation d’un dépôt Git..." << std::endl;
        std::system((cdCmd + "git init").c_str());
        std::system((cdCmd + "git add .").c_str());
        std::system((cdCmd + "git commit -m \"Initial commit - Rogue Pack\"").c_str());
    } else {
        std::cout << "🌀 Commit Git automatique..." << std::endl;
        std::system((cdCmd + "git add .").c_str());
        std::system((cdCmd + "git commit -m \"Update - Rogue Pack auto backup\"").c_str());
    }
}

// ============================================================
// 🎯 MAIN
// ============================================================

int main(int argc, char *argv[]) {
    fs::path srcDir;
    fs::path destDir;
    bool doZip = false;
    bool doGit = false;
    bool verbose = false;

    // Analyse des arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--src" && i + 1 < argc) srcDir = argv[++i];
        else if (arg == "--dest" && i + 1 < argc) destDir = argv[++i];
        else if (arg == "--zip") doZip = true;
        else if (arg == "--git") doGit = true;
        else if (arg == "--verbose") verbose = true;
        else if (arg == "--help") {
            std::cout << "Usage: rogue_pack --src <path> --dest <path> [--zip] [--git] [--verbose]\n";
            return 0;
        }
    }

    // Si aucun argument fourni → interaction utilisateur
    if (srcDir.empty() || destDir.empty()) {
        std::string srcInput, destInput;
        std::cout << "📁 Entrez le chemin source : ";
        std::getline(std::cin, srcInput);
        std::cout << "📂 Entrez le dossier de destination : ";
        std::getline(std::cin, destInput);

        srcDir = fs::path(srcInput);
        destDir = fs::path(destInput);
    }

    try {
        std::cout << "\n🚀 Démarrage de Rogue Pack\n";
        std::vector<fs::path> filesCopied;

        copy_files(srcDir, destDir, verbose, filesCopied);
        create_gitignore(destDir);
        generate_readme(destDir, filesCopied);
        if (doGit) init_git_repo(destDir);
        if (doZip) create_zip(destDir);

        std::cout << "\n✅ Sauvegarde terminée avec succès dans : " << destDir << std::endl;
    } catch (const std::exception &ex) {
        std::cerr << "❌ Erreur : " << ex.what() << std::endl;
        return 1;
    }

    return 0;
}
