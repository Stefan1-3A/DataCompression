#include <iostream>
#include <fstream>
#include <string>
#include <chrono>

using namespace std;

string compressRLE(const string& data) {
    if (data.empty()) {
        return "";
    }

    string compressed;
    int count = 1;

    for (int i = 1; i < data.length(); i++) {
        if (data[i] == data[i - 1]) {
            count++;
        }
        else {
            compressed += to_string(count);
            compressed += data[i - 1];
            count = 1;
        }
    }

    compressed += to_string(count);
    compressed += data[data.length() - 1];

    return compressed;
}

int main() {
    string fileName;

    cout << "Choose input file (small / medium / large): ";
    cin >> fileName;

    string inputPath = "data/" + fileName + ".txt";

    ifstream inputFile(inputPath);

    if (!inputFile) {
        cout << "Error: Could not open " << inputPath << endl;
        return 1;
    }

    string data;
    getline(inputFile, data);
    inputFile.close();

    auto start = chrono::high_resolution_clock::now();

    string compressed = compressRLE(data);

    auto end = chrono::high_resolution_clock::now();

    ofstream outputFile("results/sequential_output.txt");

    if (!outputFile) {
        cout << "Error: Could not create output file.\n";
        return 1;
    }

    outputFile << compressed;
    outputFile.close();

    chrono::duration<double> duration = end - start;

    int originalSize = data.length();
    int compressedSize = compressed.length();

    double compressionRatio =
        (double)compressedSize / originalSize * 100.0;

    cout << "===== Sequential RLE Compression =====\n";
    cout << "Input file: " << inputPath << endl;
    if (data.length() <= 100) {
        cout << "Original data: " << data << endl;
    }
    else {
        cout << "Original data: [Too large to display]\n";
    }

    if (compressed.length() <= 100) {
        cout << "Compressed data: " << compressed << endl;
    }
    else {
        cout << "Compressed data: [Too large to display]\n";
    }
    cout << endl;

    cout << "Original size: "
        << originalSize
        << " characters\n";

    cout << "Compressed size: "
        << compressedSize
        << " characters\n";

    cout << "Compression ratio: "
        << compressionRatio
        << "%\n";

    cout << "Execution time: "
        << duration.count()
        << " seconds\n";

    cout << "\nCompressed output saved to results/sequential_output.txt\n";

    return 0;
}
