#include <windows.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.AI.MachineLearning.h>
#include <vector>
#include <cstdio>
#include <DirectXPackedVector.h>

using namespace winrt;
using namespace winrt::Windows::AI::MachineLearning;

int main(int argc, char** argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s <in.bin> <out.bin>\n", argv[0]);
        return 1;
    }

    init_apartment();

    FILE* file_in = fopen(argv[1], "rb");
    FILE* file_out = fopen(argv[2], "wb");
    if (!file_in || !file_out) { perror("fopen"); return 1; }

    fseek(file_in, 0, SEEK_END);
    long len = ftell(file_in);
    fseek(file_in, 0, SEEK_SET);

    std::vector<unsigned char> buffer(len);
    if (len > 0 && fread(buffer.data(), 1, len, file_in) != (size_t)len) {
        perror("fread"); return 1;
    }

    // bytes 0..255  ->  normalized floats 0.0 .. 1.0
    std::vector<float> normalized(len);
    for (long i = 0; i < len; ++i)
        normalized[i] = buffer[i] / 255.0f;

    // floats -> tensor; TensorFloat16Bit stores them as half precision
    std::vector<int64_t> shape{ 1, static_cast<int64_t>(len) };
    TensorFloat16Bit tensor = TensorFloat16Bit::CreateFromArray(
        shape,
        array_view<float const>(normalized.data(), normalized.data() + len));

    // print the values (GetAsVectorView gives them back as 32-bit floats)
    auto view = tensor.GetAsVectorView();
    printf("Tensor shape: [1, %ld]\n", len);
    for (uint32_t i = 0; i < view.Size(); ++i) {
        printf("%.4f ", view.GetAt(i));
        if ((i + 1) % 8 == 0) printf("\n");
    }
    printf("\n");

    // tensor -> out.bin  (raw 16-bit half bits, 2 bytes per element)
    std::vector<float> out(view.Size());
    view.GetMany(0, out);
    for (float f : out) {
        uint16_t half = DirectX::PackedVector::XMConvertFloatToHalf(f);
        fwrite(&half, sizeof(half), 1, file_out);
    }

    fclose(file_in);
    fclose(file_out);
    return 0;
}
