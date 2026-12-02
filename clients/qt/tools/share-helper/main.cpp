#include <windows.applicationmodel.datatransfer.h>
#include <winstring.h>
#include <winrt/Windows.ApplicationModel.DataTransfer.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.h>
#include <ShObjIdl_core.h>
#include <roapi.h>
#include <windows.h>
#include <string>

using namespace winrt;
using winrt::Windows::ApplicationModel::DataTransfer::DataTransferManager;
using winrt::Windows::ApplicationModel::DataTransfer::DataRequestedEventArgs;
using winrt::Windows::Storage::StorageFile;
using winrt::Windows::Storage::IStorageItem;

int wmain(int argc, wchar_t **argv)
{
    if (argc < 2) return 2;
    init_apartment(apartment_type::single_threaded);
    const std::wstring path = argv[1];
    HWND hwnd = argc > 2 ? reinterpret_cast<HWND>(_wcstoui64(argv[2], nullptr, 10))
                         : GetForegroundWindow();

    HSTRING cls{};
    WindowsCreateString(RuntimeClass_Windows_ApplicationModel_DataTransfer_DataTransferManager,
                        static_cast<UINT32>(wcslen(RuntimeClass_Windows_ApplicationModel_DataTransfer_DataTransferManager)), &cls);
    IDataTransferManagerInterop *interop = nullptr;
    if (FAILED(RoGetActivationFactory(cls, __uuidof(IDataTransferManagerInterop), reinterpret_cast<void **>(&interop))) || !interop)
        return 3;
    ABI::Windows::ApplicationModel::DataTransfer::IDataTransferManager *raw = nullptr;
    if (FAILED(interop->GetForWindow(hwnd, __uuidof(ABI::Windows::ApplicationModel::DataTransfer::IDataTransferManager), reinterpret_cast<void **>(&raw))) || !raw)
        return 4;
    DataTransferManager mgr{ raw, take_ownership_from_abi };
    auto file = winrt::Windows::Storage::StorageFile::GetFileFromPathAsync(path).get();
    mgr.DataRequested([file](DataTransferManager const &, DataRequestedEventArgs const &args) {
        auto items = single_threaded_vector<winrt::Windows::Storage::IStorageItem>();
        items.Append(file);
        args.Request().Data().SetStorageItems(items);
        args.Request().Data().Properties().Title(L"Hoshinoumi");
    });
    if (FAILED(interop->ShowShareUIForWindow(hwnd))) return 5;
    Sleep(60000);
    interop->Release();
    return 0;
}
