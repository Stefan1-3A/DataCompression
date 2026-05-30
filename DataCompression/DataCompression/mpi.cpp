#include <mpi.h>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cctype>

using namespace std;

string compressRLE(const string& data) {
    if (data.empty()) return "";

    string result;
    int count = 1;

    for (int i = 1; i < data.size(); i++) {
        if (data[i] == data[i - 1]) {
            count++;
        }
        else {
            result += to_string(count) + data[i - 1];
            count = 1;
        }
    }

    result += to_string(count) + data.back();
    return result;
}

void addRun(vector<pair<char, int>>& runs, char ch, int count) {
    if (!runs.empty() && runs.back().first == ch)
        runs.back().second += count;
    else
        runs.push_back({ ch, count });
}

string mergeRLEParts(const vector<string>& parts) {
    vector<pair<char, int>> runs;

    for (const string& part : parts) {
        int count = 0;

        for (char c : part) {
            if (isdigit(c)) {
                count = count * 10 + (c - '0');
            }
            else {
                addRun(runs, c, count);
                count = 0;
            }
        }
    }

    string result;

    for (auto run : runs) {
        result += to_string(run.second) + run.first;
    }

    return result;
}

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);

    int rank, processCount;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processCount);

    string data, inputPath;
    int dataSize = 0;
    double startTime = 0;

    if (rank == 0) {
        string fileName;

        cout << "Choose input file (small / medium / large): ";
        cin >> fileName;

        inputPath = "data/" + fileName + ".txt";

        ifstream inputFile(inputPath);

        if (!inputFile) {
            cout << "Error: Could not open " << inputPath << endl;
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        getline(inputFile, data);
        inputFile.close();

        dataSize = data.size();
        startTime = MPI_Wtime();
    }

    MPI_Bcast(&dataSize, 1, MPI_INT, 0, MPI_COMM_WORLD);

    int baseSize = dataSize / processCount;
    int remainder = dataSize % processCount;

    vector<int> sendCounts(processCount);
    vector<int> displacements(processCount);

    int offset = 0;

    for (int i = 0; i < processCount; i++) {
        sendCounts[i] = baseSize + (i < remainder ? 1 : 0);
        displacements[i] = offset;
        offset += sendCounts[i];
    }

    int localSize = sendCounts[rank];
    string localData(localSize, ' ');

    MPI_Scatterv(
        rank == 0 ? &data[0] : nullptr,
        sendCounts.data(),
        displacements.data(),
        MPI_CHAR,
        &localData[0],
        localSize,
        MPI_CHAR,
        0,
        MPI_COMM_WORLD
    );

    string localCompressed = compressRLE(localData);
    int localCompressedSize = localCompressed.size();

    vector<int> compressedSizes(processCount);
    vector<int> compressedDisplacements(processCount);

    MPI_Gather(
        &localCompressedSize,
        1,
        MPI_INT,
        compressedSizes.data(),
        1,
        MPI_INT,
        0,
        MPI_COMM_WORLD
    );

    string allCompressed;

    if (rank == 0) {
        int totalSize = 0;

        for (int i = 0; i < processCount; i++) {
            compressedDisplacements[i] = totalSize;
            totalSize += compressedSizes[i];
        }

        allCompressed.resize(totalSize);
    }

    MPI_Gatherv(
        &localCompressed[0],
        localCompressedSize,
        MPI_CHAR,
        rank == 0 ? &allCompressed[0] : nullptr,
        compressedSizes.data(),
        compressedDisplacements.data(),
        MPI_CHAR,
        0,
        MPI_COMM_WORLD
    );

    if (rank == 0) {
        vector<string> partialResults;

        for (int i = 0; i < processCount; i++) {
            partialResults.push_back(
                allCompressed.substr(
                    compressedDisplacements[i],
                    compressedSizes[i]
                )
            );
        }

        string compressed = mergeRLEParts(partialResults);
        double duration = MPI_Wtime() - startTime;

        ofstream outputFile("results/mpi_output.txt");
        outputFile << compressed;
        outputFile.close();

        cout << "===== MPI RLE Compression =====\n";
        cout << "Input file: " << inputPath << endl;
        cout << "Number of processes: " << processCount << endl;

        if (data.size() <= 100)
            cout << "Original data: " << data << endl;
        else
            cout << "Original data: [Too large to display]\n";

        if (compressed.size() <= 100)
            cout << "Compressed data: " << compressed << endl;
        else
            cout << "Compressed data: [Too large to display]\n";

        cout << "\nOriginal size: " << data.size() << " characters\n";
        cout << "Compressed size: " << compressed.size() << " characters\n";
        cout << "Compression ratio: "
            << (double)compressed.size() / data.size() * 100.0
            << "%\n";
        cout << "Execution time: " << duration << " seconds\n";
        cout << "\nCompressed output saved to results/mpi_output.txt\n";
    }

    MPI_Finalize();
    return 0;
}
