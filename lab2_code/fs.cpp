#include <iostream>
#include "fs.h"
#include <cstring>
#include <stack>
#include <sstream>
#include <vector>

FS::FS()
{
    std::cout << "FS::FS()... Creating file system\n";

    disk.read(FAT_BLOCK, (uint8_t*)fat);
    currentDir = ROOT_BLOCK;
}

FS::~FS()
{

}

int FS::getFileIndex(int directory, std::string filepath, int& index)
{
    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry);
    dir_entry directoryEntries[nrOfEntries];

    if (disk.read(directory, (uint8_t*)directoryEntries) != 0) {
        std::cout << "Something went wrong, cannot read from Root directory\n";
        return -1;
    }

    index = -1; 

    // loop every row and find the matching filename
    for (int i = 0; i < nrOfEntries; i++) {
        if (strcmp(directoryEntries[i].file_name, filepath.c_str()) == 0) {
            
            index = i; // remember this row
        }
    }

    if (index == -1) {
        return -1;
    }

    return 0;
}

int
FS::readFile(int fileindex, std::string& content)
{
    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry);
    dir_entry root_dir[nrOfEntries];

    if (disk.read(currentDir, (uint8_t*)root_dir) != 0) {
        std::cout << "Something went wrong, cannot read from Root directory\n";
        return -1;
    }

    int currentBlock = root_dir[fileindex].first_blk;
    int remainingBytes = root_dir[fileindex].size;

    int block_count = 0;

    //Get all the content from previous file and move them into content string 
    while (remainingBytes > 0 && currentBlock != FAT_EOF) {

        uint8_t buffer[BLOCK_SIZE]; // temp space for 4096 bytes

        if (disk.read(currentBlock, buffer) != 0) {
            return -1;
        }

        // take the smallest number
        int contentBytes = std::min(remainingBytes, BLOCK_SIZE);
        
        content.append(reinterpret_cast<char*>(buffer), contentBytes);

        block_count++;
        
        remainingBytes -= contentBytes;
        currentBlock = fat[currentBlock];
    }

    return 0;
}

int
FS::readFile(dir_entry entry, std::string& content)
{
    int currentBlock = entry.first_blk;
    int remainingBytes = entry.size;

    int block_count = 0;

    //Get all the content from previous file and move them into content string 
    while (remainingBytes > 0 && currentBlock != FAT_EOF) {

        uint8_t buffer[BLOCK_SIZE]; // temp space for 4096 bytes

        if (disk.read(currentBlock, buffer) != 0) {
            return -1;
        }

        // take the smallest number
        int contentBytes = std::min(remainingBytes, BLOCK_SIZE);
        
        content.append(reinterpret_cast<char*>(buffer), contentBytes);

        block_count++;
        
        remainingBytes -= contentBytes;
        currentBlock = fat[currentBlock];
    }

    return 0;
}

int
FS::findFreeEntry(dir_entry *entries, int& index)
{
    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry);
    index = -1; 

    //Find a free entry in the directory
    for (int i = 0; i < nrOfEntries; i++) {

        //Check if directory is empty 
        if (entries[i].file_name[0] == '\0') {
            index = i;
            break;
        }
    }

    if (index == -1) {
        return -1;
    }

    return 0;
}

int
FS::getEntry(int directory, std::string entryName, dir_entry& entry) 
{
    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry);
    dir_entry directoryEntries[nrOfEntries];

    if (disk.read(directory, (uint8_t*)directoryEntries) == -1) {
        std::cout << "Something went wrong, cannot read from directory\n";
        return -1;
    }

    // loop every row and find the matching filename
    for (int i = 0; i < nrOfEntries; i++) {
        if (strcmp(directoryEntries[i].file_name, entryName.c_str()) == 0) {

            entry = directoryEntries[i];
            return 0;            
        }
    }

    //Cannot find an entry in the directory
    return -1;
}

int
FS::resolvePath(std::string filepath, dir_entry& entry) 
{
    if (filepath == "/") {
        entry.first_blk = ROOT_BLOCK;
        entry.type = TYPE_DIR;

        return 0;
    }

    std::stringstream ss(filepath);
    std::string word; 
    std::vector<std::string> parts; 
    
    while (std::getline(ss, word, '/')) {
        parts.push_back(word);
    }
    
    int directory = currentDir; 
    entry.first_blk = directory;

    //If there is no path, then there is no path to resolve here.
    if (parts.size() == 1) {
        //Try to find an entry, if not default to the currentDir.
        getEntry(directory, filepath, entry);

        return 0;
    }

    int startingPosition = 0; 

    //Absolute path 
    if (parts[0].empty()) {
        directory = ROOT_BLOCK;
        startingPosition = 1;
    }

    dir_entry tempEntry = {};

    for (int i = startingPosition; i < parts.size(); i++) {

        int result = getEntry(directory, parts[i], tempEntry);

        if (result == -1 && i == parts.size() -1) {
            break; 
        }

        if (i < parts.size() - 1) {
            if (tempEntry.type != TYPE_DIR) {
                return -1;
            }

            directory = tempEntry.first_blk;
        }
    }

    entry = tempEntry;

    return 0;
}

std::string
FS::getFileNameFromPath(std::string filepath) 
{
    std::stringstream ss(filepath);
    std::string word; 
    std::vector<std::string> parts; 
    
    while (std::getline(ss, word, '/')) {
        parts.push_back(word);
    }

    return parts[parts.size() - 1];
}

int
FS::findDirectoryForFile(std::string filePath, std::string fileName)
{
    dir_entry sourceDirectoryEntry = {};
    sourceDirectoryEntry.first_blk = currentDir;
    sourceDirectoryEntry.type == TYPE_DIR;
    std::string sourcePath = filePath;

    if (sourcePath.find('/') != std::string::npos) {
        std::string fileEnd = "/" + std::string(fileName);
        std::string sourceDirectoryPath = sourcePath;
        sourceDirectoryPath.erase(sourceDirectoryPath.size() - fileEnd.length());
    
        if (sourceDirectoryPath.empty()){
            sourceDirectoryPath = "/";
        }

        resolvePath(sourceDirectoryPath, sourceDirectoryEntry);

        return sourceDirectoryEntry.first_blk;
    }

    return currentDir;
}

// formats the disk, i.e., creates an empty file system
int
FS::format()
{
    for (int i = 0; i < BLOCK_SIZE/2; i++) {
        fat[i] = FAT_FREE;
    }

    // sets index 0 and 1 to -1 (used)
    fat[ROOT_BLOCK] = FAT_EOF;
    fat[FAT_BLOCK] = FAT_EOF;

    // Empty ROOT directory with all 0
    uint8_t root[BLOCK_SIZE] = {0};

    if (disk.write(ROOT_BLOCK, root) != 0) { // block 0
        
        return -1;
    }

    if (disk.write(FAT_BLOCK, (uint8_t*)fat) != 0) { // block 1

        return -1;
    }
    currentDir = ROOT_BLOCK; // mkdir

    return 0;

}

// create <filepath> creates a new file on the disk, the data content is
// written on the following rows (ended with an empty row)
int
FS::create(std::string filepath)
{
    std::cout << "FS::create(" << filepath << ")\n";

    dir_entry root_dir[BLOCK_SIZE / sizeof(dir_entry)];
    disk.read(currentDir, (uint8_t*)root_dir);

    int free_entry = -1;

    for (int i = 0; i < BLOCK_SIZE / sizeof(dir_entry); i++) {

        //Check if directory is empty 
        if (root_dir[i].file_name[0] != '\0') {

            if (strcmp(root_dir[i].file_name, filepath.c_str()) == 0) {
                std::cout << "File already exists!\n";
                return -1;
            }   
        }

        else if (free_entry == -1) {
            free_entry = i;
        }
    }

    if (free_entry == -1) {
        std::cout << "Directory is full!\n";
        return -1;
    }

    dir_entry entry{};

    std::string content; 
    std::string line; 

    while (true) { 
        std::getline(std::cin, line); 

        if (line.empty()) {
            break;
        }   

        content += line + "\n";
    }
    
    if (content.length() == 0) {
        //case for 0 content
    }

    strncpy(entry.file_name, filepath.c_str(), sizeof(entry.file_name) - 1);
    entry.file_name[55] = '\0';
    entry.size = content.length();

    int fat_blocks_needed = (content.length() + BLOCK_SIZE - 1) / BLOCK_SIZE;
    int* fat_blocks = new int[fat_blocks_needed];
    int fat_count = 0;

    //Find free fat indexes 
    for (int i = 0; i < BLOCK_SIZE / 2; i++) {
        if (fat_count == fat_blocks_needed) {
            break;
        }

        if (fat[i] == FAT_FREE) {
            fat_blocks[fat_count] = i;
            fat_count++; 
        }
    }

    if (fat_count < fat_blocks_needed) {
        std::cout << "Not enough memory.\n";
        return -1;
    }

    entry.first_blk = fat_blocks[0];
    entry.type = 0; 
    entry.access_rights = 0x06;

    root_dir[free_entry] = entry;

    //Modify the fat array properly 
    for (int i = 0; i < fat_blocks_needed; i++) {
        //If index is at the end, set it as EOF and break
        if (i == fat_blocks_needed - 1) {
            fat[fat_blocks[i]] = FAT_EOF;
            break;
        }

        fat[fat_blocks[i]] = fat_blocks[i + 1];
    }

    for (int i = 0; i < fat_blocks_needed; i++) {
        uint8_t buffer[BLOCK_SIZE] = {0};
        int offset = i * BLOCK_SIZE;

        int bytes_to_copy = std::min(
            (int)content.length() - offset,
            BLOCK_SIZE
        );

        std::memcpy(buffer, content.data() + offset, bytes_to_copy);

        if (disk.write(fat_blocks[i], buffer) != 0) {
            return -1;
        }
    }

    if (disk.write(FAT_BLOCK, (uint8_t*)fat) != 0) {
        return -1;
    }

    if (disk.write(currentDir, (uint8_t*)root_dir) != 0) {
        return -1;
    }

    delete[] fat_blocks;

    return 0;
}

// cat <filepath> reads the content of a file and prints it on the screen
int
FS::cat(std::string filepath)
{
    std::cout << "FS::cat(" << filepath << ")\n";

    // read the current dir and make space for 64 in memory (rows)
    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry);
    dir_entry currentEntries[nrOfEntries];

    if (disk.read(currentDir, (uint8_t*)currentEntries) != 0) {
        std::cout << "Something went wrong, cannot read from current directory\n";
        return -1;
    }

    int foundMatch = -1;

    // loop every row and find the matching filename
    for (int i = 0; i < nrOfEntries; i++) {

        if (strcmp(currentEntries[i].file_name, filepath.c_str()) == 0) {
            
            foundMatch = i; // remember this row
            break;
        }
    }

    if (foundMatch == -1) {
        std::cout << "FILE NOT FOUND\n";
        
        return -1;
    }
    if (currentEntries[foundMatch].type == TYPE_DIR) {
        std::cout << "ERROR: This is a directory and NOT A FILE\n";
        return -1;
    }

    if (!(currentEntries[foundMatch].access_rights & READ)) {
        std::cout << "ERROR: Cannot read this file\n";
        return -1;
    }

    // Start at block foundMatch with remainingBytes
    int currentBlock = currentEntries[foundMatch].first_blk;
    int remainingBytes = currentEntries[foundMatch].size;

    while (remainingBytes > 0 && currentBlock != FAT_EOF) {

        uint8_t buffer[BLOCK_SIZE]; // temp space for 4096 bytes

        if (disk.read(currentBlock, buffer) != 0) {
            return -1;
        }
        // take the smallest number
        int printBytes = std::min(remainingBytes, BLOCK_SIZE);
        
        std::cout.write((char*) buffer, printBytes);

        remainingBytes -= printBytes;
        currentBlock = fat[currentBlock];
    }

    return 0;
}

// ls lists the content in the currect directory (files and sub-directories)
int
FS::ls()
{
    // Copy currentDir into entries
    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry); // 64 rows
    dir_entry entries[nrOfEntries];

    if (disk.read(currentDir, (uint8_t*)entries) != 0) {
        return -1;
    }

     std::cout << "name\t type\t accessrights\t size\n"; // header

    // Loop thru rows and print out used rows ( SKIP unused rows thats '\0' and "..")
    for (int i = 0; i < nrOfEntries; i++) {

        if (entries[i].file_name[0] == '\0' || strcmp(entries[i].file_name, "..") == 0) {
            continue;
        }

        // rwx printouts 
        std::string accesRightText = "---";

        if (entries[i].access_rights & READ) {
            accesRightText[0] = 'r';
        }
        if (entries[i].access_rights & WRITE) {
            accesRightText[1] = 'w';
        }
        if (entries[i].access_rights & EXECUTE) {
            accesRightText[2] = 'x';
        }
        
        if (entries[i].type == TYPE_DIR) {

            std::cout << entries[i].file_name << "\t dir\t " << accesRightText << "\t -\n";
        }
        else {
            std::cout << entries[i].file_name << "\t file\t " << accesRightText << "\t " << entries[i].size << "\n";
        }
    }

    return 0;
}

// cp <sourcepath> <destpath> makes an exact copy of the file
// <sourcepath> to a new file <destpath>
int
FS::cp(std::string sourcepath, std::string destpath)
{
    std::cout << "FS::cp(" << sourcepath << "," << destpath << ")\n";

    dir_entry sourceEntry = {};
    dir_entry destinationEntry = {};
    
    if (resolvePath(sourcepath, sourceEntry) == -1) {
        std::cout << "Error: Source file was not found. \n";
    }

    resolvePath(destpath, destinationEntry);
    
    if (destinationEntry.type == TYPE_FILE && sourceEntry.file_name == destinationEntry.file_name) {
        std::cout << "Error: Another source file exist with the same name. \n";
        return -1;
    }

    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry);
    dir_entry currentEntries[nrOfEntries];

    std::string content;
    readFile(sourceEntry, content);

    //Find free fat indexes for block count 
    int block_count = (content.length() + BLOCK_SIZE - 1) / BLOCK_SIZE;
    int* fat_blocks = new int[block_count];
    int fat_count = 0;

    for (int i = 0; i < BLOCK_SIZE / 2; i++) {
        if (fat_count == block_count) {
            break;
        }

        if (fat[i] == FAT_FREE) {
            fat_blocks[fat_count] = i;
            fat_count++; 
        }
    }

    if (fat_count < block_count) {
        std::cout << "Not enough memory.\n";
        return -1;
    }

    //Create an entry
    dir_entry entry{};
    entry.file_name[55] = '\0';
    entry.size = content.length();
    entry.first_blk = fat_blocks[0];
    entry.type = 0; 
    entry.access_rights = READ | WRITE | EXECUTE;

    int destinationBlock = currentDir;
    
    if (destinationEntry.type == TYPE_DIR) {
        destinationBlock = destinationEntry.first_blk;
        
        strncpy(entry.file_name, sourcepath.c_str(), sizeof(entry.file_name) - 1);

        if (disk.read(destinationBlock, (uint8_t*)currentEntries) != 0) {
            delete[] fat_blocks;
            return -1;
        }
    }
    else {
        strncpy(entry.file_name, destpath.c_str(), sizeof(entry.file_name) - 1);

        if (disk.read(destinationBlock, (uint8_t*)currentEntries) != 0) {
            delete[] fat_blocks;
            return -1;
        }
    }

    int free_entry = -1; 
    
    if (findFreeEntry(currentEntries, free_entry) == -1) {
        std::cout << "Directory is full!\n";

        delete[] fat_blocks;
        return -1;
    }

    currentEntries[free_entry] = entry;

    if (disk.write(destinationBlock, (uint8_t*)currentEntries) != 0) {
        delete[] fat_blocks;
        return -1;
    }

    //Modify the fat array properly 
    for (int i = 0; i < block_count; i++) {
        //If index is at the end, set it as EOF and break
        if (i == block_count - 1) {
            fat[fat_blocks[i]] = FAT_EOF;
            break;
        }

        fat[fat_blocks[i]] = fat_blocks[i + 1];
    }

    for (int i = 0; i < block_count; i++) {
        uint8_t buffer[BLOCK_SIZE] = {0};
        int offset = i * BLOCK_SIZE;

        int bytes_to_copy = std::min((int)content.length() - offset, BLOCK_SIZE);

        std::memcpy(buffer, content.data() + offset, bytes_to_copy);

        if (disk.write(fat_blocks[i], buffer) != 0) {
            delete[] fat_blocks;
            return -1;
        }
    }

    if (disk.write(FAT_BLOCK, (uint8_t*)fat) != 0) {
        delete[] fat_blocks;
        return -1;
    }

    delete[] fat_blocks;

    return 0;
}

// mv <sourcepath> <destpath> renames the file <sourcepath> to the name <destpath>,
// or moves the file <sourcepath> to the directory <destpath> (if dest is a directory)
int
FS::mv(std::string sourcepath, std::string destpath)
{
    std::cout << "FS::mv(" << sourcepath << "," << destpath << ")\n";

    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry);

    dir_entry sourceEntry = {};
    dir_entry destinationEntry = {};

    if (resolvePath(sourcepath, sourceEntry) == -1) {
        std::cout << "Error: Source file was not found.\n";
        return -1;
    }

    int sourceDirectoryBlock = findDirectoryForFile(sourcepath, sourceEntry.file_name);

    if (sourceEntry.type != TYPE_FILE) {
        std::cout << "Error: Source entry is not a file. \n";
        return -1; 
    }
    
    resolvePath(destpath, destinationEntry);
    
    if (destinationEntry.type == TYPE_FILE) {
        std::cout << "Error: There is an existing file at destination path. \n";
        return -1;
    }   

    dir_entry directory[nrOfEntries];
    
    if (destinationEntry.type == TYPE_DIR) {
        //Read directory and clear old entry
        disk.read(sourceDirectoryBlock, (uint8_t*)directory);

        int sourceindex = -1;
        getFileNameFromPath(sourcepath);
        getFileIndex(sourceDirectoryBlock, getFileNameFromPath(sourcepath), sourceindex);

        directory[sourceindex] = dir_entry{};

        dir_entry childEntries[nrOfEntries];
        disk.read(destinationEntry.first_blk, (uint8_t*)childEntries);
        
        int freeEntryIndex = 0; 
        if (findFreeEntry(childEntries, freeEntryIndex) == -1) {
            std::cout << "Error: No free entry in the directory. \n";
            return -1;
        }

        childEntries[freeEntryIndex] = sourceEntry;

        if(disk.write(sourceDirectoryBlock, (uint8_t*)directory)) {
            return -1;
        }

        if(disk.write(destinationEntry.first_blk, (uint8_t*)childEntries)) {
            return -1;
        }
    }
    else 
    {
        disk.read(sourceDirectoryBlock, (uint8_t*)directory);

        int sourceIndex = -1; 
        getFileIndex(sourceDirectoryBlock, sourceEntry.file_name, sourceIndex);

        dir_entry entry{};

        strncpy(entry.file_name, destpath.c_str(), sizeof(entry.file_name) - 1);
        entry.file_name[55] = '\0';
        entry.size = sourceEntry.size;
        entry.first_blk = sourceEntry.first_blk;
        entry.type = sourceEntry.type;
        entry.access_rights = sourceEntry.access_rights;
        
        //Overwrite the previous entry with the new entry
        directory[sourceIndex] = entry;
    }

    //Save it to the disk 
    if (disk.write(currentDir, (uint8_t*)directory) != 0) {
        return -1;
    }

    return 0;
}

// rm <filepath> removes / deletes the file <filepath>
int
FS::rm(std::string filepath)
{
    std::cout << "FS::rm(" << filepath << ")\n";

    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry);

    dir_entry entry = {};

    resolvePath(filepath, entry);

    int current_block = entry.first_blk; 

    //check if the directory has more than 1 item
    if (entry.type == TYPE_DIR) {
        dir_entry childEntries[nrOfEntries]; 
        disk.read(current_block, (uint8_t*)childEntries);

        int entryCount = 0;

        for (int i = 0; i < nrOfEntries; i++) {
            if (childEntries[i].file_name[0] != '\0') {

                //Exclude parent directory entry
                if (childEntries[i].file_name[0] == '.' &&
                    childEntries[i].file_name[1] == '.') {
                        continue;
                    }

                entryCount++;

                if (entryCount >= 1){
                    break;
                }
            }
        }

        //If entry count is higher than 2 then the directory is not empty.
        if (entryCount >= 1) {
            std::cout << "Directory is not empty. \n";
            return -1;
        }
    }

    while (current_block != FAT_EOF) {
        int next_block = fat[current_block];

        fat[current_block] = FAT_FREE;

        current_block = next_block;
    }

    fat[current_block] = FAT_FREE;

    int directoryBlock = findDirectoryForFile(filepath, entry.file_name);

    std::string fileName = getFileNameFromPath(filepath);

    int fileIndex = -1;
    getFileIndex(directoryBlock, fileName, fileIndex);
    
    dir_entry current_directory[nrOfEntries];
    disk.read(directoryBlock, (uint8_t*)current_directory);

    current_directory[fileIndex] = dir_entry{};

    if (disk.write(FAT_BLOCK, (uint8_t*)fat) != 0) {
        return -1;
    }

    if (disk.write(directoryBlock, (uint8_t*)current_directory) != 0) {
        return -1;
    }

    return 0;
}

// append <filepath1> <filepath2> appends the contents of file <filepath1> to
// the end of file <filepath2>. The file <filepath1> is unchanged.
int
FS::append(std::string filepath1, std::string filepath2)
{
    std::cout << "FS::append(" << filepath1 << "," << filepath2 << ")\n";

    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry);
    dir_entry root_dir[nrOfEntries];

    if (disk.read(ROOT_BLOCK, (uint8_t*)root_dir) != 0) {
        std::cout << "Something went wrong, cannot read from Root directory\n";
        return -1;
    }

    int foundSourceFile = -1; 
    int foundDestinationFile = -1;

    if (getFileIndex(currentDir, filepath1, foundSourceFile) == -1){
        return -1;
    }
    if (getFileIndex(currentDir, filepath2, foundDestinationFile) == -1){
        return -1;
    }

    if (!(root_dir[foundSourceFile].access_rights & READ)) {
        std::cout << "ERROR: cannot read the src file\n";
        return -1;
    }

    if (!(root_dir[foundDestinationFile].access_rights & WRITE)) {
        std::cout << "ERROR: cannot write to destination file\n";
        return -1;
    }

    std::string sourceContent;
    std::string destContent;

    if (readFile(foundSourceFile, sourceContent) == -1) {
        return -1;
    }

    if (readFile(foundDestinationFile, destContent) == -1) {
        return -1;
    }
    

    destContent += sourceContent;

    int fat_blocks_needed = (destContent.length() + BLOCK_SIZE - 1) / BLOCK_SIZE;
    int* fat_blocks = new int[fat_blocks_needed];
    int fat_count = 0;

    //Find free fat indexes 
    for (int i = 0; i < BLOCK_SIZE / 2; i++) {
        if (fat_count == fat_blocks_needed) {
            break;
        }

        if (fat[i] == FAT_FREE) {
            fat_blocks[fat_count] = i;
            fat_count++; 
        }
    }

    if (fat_count < fat_blocks_needed) {
        std::cout << "Not enough memory.\n";
        return -1;
    }

    //Modify the fat array properly 
    for (int i = 0; i < fat_blocks_needed; i++) {
        //If index is at the end, set it as EOF and break
        if (i == fat_blocks_needed - 1) {
            fat[fat_blocks[i]] = FAT_EOF;
            break;
        }

        fat[fat_blocks[i]] = fat_blocks[i + 1];
    }

    for (int i = 0; i < fat_blocks_needed; i++) {
        uint8_t buffer[BLOCK_SIZE] = {0};
        int offset = i * BLOCK_SIZE;

        int bytes_to_copy = std::min(
            (int)destContent.length() - offset,
            BLOCK_SIZE
        );

        std::memcpy(buffer, destContent.data() + offset, bytes_to_copy);

        if (disk.write(fat_blocks[i], buffer) != 0) {
            return -1;
        }
    }
    
    //Free the old FAT chain. 
    int current_block = root_dir[foundDestinationFile].first_blk; 

    while (current_block != FAT_EOF) {
        int next_block = fat[current_block];

        fat[current_block] = FAT_FREE;

        current_block = next_block;
    }

    dir_entry entry{};

    strncpy(entry.file_name, filepath2.c_str(), sizeof(entry.file_name) - 1);
    entry.file_name[55] = '\0';
    entry.size = destContent.length();

    entry.first_blk = fat_blocks[0];
    entry.type = 0;
    // Keeps now the old access right and doesnt change with Append
    entry.access_rights = root_dir[foundDestinationFile].access_rights;

    //Add the entry to the directory
    root_dir[foundDestinationFile] = entry;


    if (disk.write(FAT_BLOCK, (uint8_t*)fat) != 0) {
        return -1;
    }

    if (disk.write(ROOT_BLOCK, (uint8_t*)root_dir) != 0) {
        return -1;
    }

    delete[] fat_blocks;

    return 0;
}

// mkdir <dirpath> creates a new sub-directory with the name <dirpath>
// in the current directory
int
FS::mkdir(std::string dirpath)
{
    std::cout << "FS::mkdir(" << dirpath << ")\n";

    // Checks for dir name and length
    if (dirpath == "..") {
        std::cout << "This directory name is INVALID\n";
        return -1;
    }

    if (dirpath.length() > 55) {
        std::cout << "This name is too long\n";
        return -1;
    }

    int parentDirectory = currentDir;

    dir_entry entry = {}; 

    if (resolvePath(dirpath, entry) == -1){
        std::cout << "Error: Could not resolve path. \n";
        return -1;
    } 

    dirpath = getFileNameFromPath(dirpath);

    //Prevent duplicate directories being created.
    if (entry.file_name == dirpath) {
        std::cout << "Error: Cannot create directory due to existing directory with the same name. \n";
        return -1;
    }

    parentDirectory = entry.first_blk;


    // currentEntries == parents table
    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry);
    dir_entry currentEntries[nrOfEntries];

    if (disk.read(parentDirectory, (uint8_t*)currentEntries) != 0) {
        return -1;
    }

    // Find a free BLOCK for the new dir
    int newBlock = -1;

    for (int i = 0; i < BLOCK_SIZE / 2; i++) {

        if (fat[i] == FAT_FREE) {

            newBlock = i;
            break;
        }
    }
    if (newBlock == -1) {
        std::cout << "Disk space is full\n";
        return -1;
    }

    // Create the new directory own table only containing ".."
    // newEntries == new directory table
    dir_entry newEntries[nrOfEntries] = {};

    strcpy(newEntries[0].file_name, "..");
    newEntries[0].first_blk = parentDirectory;
    newEntries[0].type = TYPE_DIR;
    newEntries[0].access_rights = READ | WRITE | EXECUTE; // rwx 

    if (disk.write(newBlock, (uint8_t*)newEntries) != 0) {
        return -1;
    }

    // Set the "newBlock" as used on the disk
    fat[newBlock] = FAT_EOF;

    if (disk.write(FAT_BLOCK, (uint8_t*)fat) != 0) {
        return -1;
    }

    // One row describing the new dir and put into currentEntries (parents table)
    dir_entry new_entry {};

    strncpy(new_entry.file_name, dirpath.c_str(), sizeof(new_entry.file_name) - 1);
    new_entry.size = 0;
    new_entry.first_blk = newBlock;
    new_entry.type = TYPE_DIR;
    new_entry.access_rights = READ | WRITE | EXECUTE;

    int freeEntry = -1;
    findFreeEntry(currentEntries, freeEntry);
    currentEntries[freeEntry] = new_entry;

    if (disk.write(parentDirectory, (uint8_t*)currentEntries) != 0) {
        return -1;
    }

    return 0;
}

// cd <dirpath> changes the current (working) directory to the directory named <dirpath>
int
FS::cd(std::string dirpath)
{
    std::cout << "FS::cd(" << dirpath << ")\n";

    dir_entry entry = {};
    
    if (resolvePath(dirpath, entry) == -1) {
        std::cout << "Error: No valid directory was found. \n";
    }

    if (entry.type == TYPE_FILE) {
        std::cout << "Error: trying to use CD for a file. \n";
        return -1;
    }

    currentDir = entry.first_blk;

    return 0;
}

// pwd prints the full path, i.e., from the root directory, to the current
// directory, including the currect directory name
int
FS::pwd()
{
    std::string path;

    int tempDirectory = currentDir;
    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry);
    
    while (tempDirectory != ROOT_BLOCK) {
        //Read the current directory and find parent which is at [0]
        dir_entry currentEntries[nrOfEntries];
        disk.read(tempDirectory, (uint8_t*)currentEntries);

        int parentBlock = currentEntries[0].first_blk;
        
        //Read from the parent entry
        dir_entry parentEntries[nrOfEntries];
        disk.read(parentBlock, (uint8_t*)parentEntries);
        
        //Find the entry matching the tempDirectory and add it to the path. 
        for (int i = 0; i < nrOfEntries; i++) {
            if (parentEntries[i].file_name[0] != '\0') {
                if (parentEntries[i].first_blk == tempDirectory) {

                    path.insert(0, "/" + std::string(parentEntries[i].file_name));
                    break;
                }
            }
        }

        //Step up through the parent
        tempDirectory = parentBlock;
    }

    if (path.empty()) {
        path = "/";
    }

    std::cout << path << std::endl; 

    return 0;
}

// chmod <accessrights> <filepath> changes the access rights for the
// file <filepath> to <accessrights>.
int
FS::chmod(std::string accessrights, std::string filepath)
{
    std::cout << "FS::chmod(" << accessrights << "," << filepath << ")\n";

    if (accessrights.length() != 1 || accessrights[0] < '0' || accessrights[0] > '7') {

        std::cout << "ERROR: Enter a valid digit between 0-7";
        return -1;
    }

    int nrOfEntries = BLOCK_SIZE / sizeof(dir_entry);
    dir_entry currentEntries[nrOfEntries];

    if (disk.read(currentDir, (uint8_t*)currentEntries) != 0) {
        return -1;
    }


    int index = -1;
    if (getFileIndex(currentDir, filepath, index) == -1) {

        std::cout << "ERROR: NOT FOUND";
        return -1;
    }

    currentEntries[index].access_rights = accessrights[0] - '0'; // Ascii subtraction

    if (disk.write(currentDir, (uint8_t*)currentEntries) != 0) {
        return -1;
    }

    return 0;
}
