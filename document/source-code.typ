#import "@preview/typo-stp:0.2.1": source-text

#show raw: set text(size: 7.5pt, font: "Courier New")

#source-text(path("listing/firmware/platformio.ini"), "firmware/platformio.ini")

#source-text(path("listing/firmware/include/AccessCache.h"), "firmware/include/AccessCache.h")

#source-text(path("listing/firmware/include/AccessController.h"), "firmware/include/AccessController.h")

#source-text(path("listing/firmware/include/AccessList.h"), "firmware/include/AccessList.h")

#source-text(path("listing/firmware/include/ApiClient.h"), "firmware/include/ApiClient.h")

#source-text(path("listing/firmware/include/AppMessages.h"), "firmware/include/AppMessages.h")

#source-text(path("listing/firmware/include/Config.h"), "firmware/include/Config.h")

#source-text(path("listing/firmware/include/Crypto.h"), "firmware/include/Crypto.h")

#source-text(path("listing/firmware/include/Indicator.h"), "firmware/include/Indicator.h")

#source-text(path("listing/firmware/include/Lock.h"), "firmware/include/Lock.h")

#source-text(path("listing/firmware/include/NetworkService.h"), "firmware/include/NetworkService.h")

#source-text(path("listing/firmware/include/OfflineJournal.h"), "firmware/include/OfflineJournal.h")

#source-text(path("listing/firmware/include/RfidReader.h"), "firmware/include/RfidReader.h")

#source-text(path("listing/firmware/include/Secrets.example.h"), "firmware/include/Secrets.example.h")

#source-text(path("listing/firmware/include/Timer.h"), "firmware/include/Timer.h")

#source-text(path("listing/firmware/include/WifiConnection.h"), "firmware/include/WifiConnection.h")

#source-text(path("listing/firmware/src/AccessCache.cpp"), "firmware/src/AccessCache.cpp")

#source-text(path("listing/firmware/src/AccessController.cpp"), "firmware/src/AccessController.cpp")

#source-text(path("listing/firmware/src/ApiClient.cpp"), "firmware/src/ApiClient.cpp")

#source-text(path("listing/firmware/src/Crypto.cpp"), "firmware/src/Crypto.cpp")

#source-text(path("listing/firmware/src/Indicator.cpp"), "firmware/src/Indicator.cpp")

#source-text(path("listing/firmware/src/Lock.cpp"), "firmware/src/Lock.cpp")

#source-text(path("listing/firmware/src/NetworkService.cpp"), "firmware/src/NetworkService.cpp")

#source-text(path("listing/firmware/src/OfflineJournal.cpp"), "firmware/src/OfflineJournal.cpp")

#source-text(path("listing/firmware/src/RfidReader.cpp"), "firmware/src/RfidReader.cpp")

#source-text(path("listing/firmware/src/Timer.cpp"), "firmware/src/Timer.cpp")

#source-text(path("listing/firmware/src/WifiConnection.cpp"), "firmware/src/WifiConnection.cpp")

#source-text(path("listing/firmware/src/main.cpp"), "firmware/src/main.cpp")

#source-text(path("listing/firmware/tools/mock_server.py"), "firmware/tools/mock_server.py")

#source-text(path("listing/server/src/RfidAccess.Server/RfidAccess.Server.csproj"), "server/src/RfidAccess.Server/RfidAccess.Server.csproj")

#source-text(path("listing/server/src/RfidAccess.Server/appsettings.json"), "server/src/RfidAccess.Server/appsettings.json")

#source-text(path("listing/server/src/RfidAccess.Server/appsettings.Development.json"), "server/src/RfidAccess.Server/appsettings.Development.json")

#source-text(path("listing/server/src/RfidAccess.Server/Properties/launchSettings.json"), "server/src/RfidAccess.Server/Properties/launchSettings.json")

#source-text(path("listing/server/src/RfidAccess.Server/Program.cs"), "server/src/RfidAccess.Server/Program.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Auth/AdminAuthenticator.cs"), "server/src/RfidAccess.Server/Auth/AdminAuthenticator.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Auth/ApiKeyHasher.cs"), "server/src/RfidAccess.Server/Auth/ApiKeyHasher.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Auth/DeviceAuthenticator.cs"), "server/src/RfidAccess.Server/Auth/DeviceAuthenticator.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Contracts/AccessCheckRequest.cs"), "server/src/RfidAccess.Server/Contracts/AccessCheckRequest.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Contracts/AccessCheckResponse.cs"), "server/src/RfidAccess.Server/Contracts/AccessCheckResponse.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Contracts/AccessListResponse.cs"), "server/src/RfidAccess.Server/Contracts/AccessListResponse.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Contracts/CommandResponse.cs"), "server/src/RfidAccess.Server/Contracts/CommandResponse.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Contracts/DeviceEventBatchRequest.cs"), "server/src/RfidAccess.Server/Contracts/DeviceEventBatchRequest.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Contracts/DeviceEventBatchResponse.cs"), "server/src/RfidAccess.Server/Contracts/DeviceEventBatchResponse.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Contracts/DeviceEventRequest.cs"), "server/src/RfidAccess.Server/Contracts/DeviceEventRequest.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Contracts/OpenRequest.cs"), "server/src/RfidAccess.Server/Contracts/OpenRequest.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Data/AppDbContext.cs"), "server/src/RfidAccess.Server/Data/AppDbContext.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Data/Migrations/20261201180157_InitialCreate.cs"), "server/src/RfidAccess.Server/Data/Migrations/20261201180157_InitialCreate.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Data/Migrations/20261201180305_FixDemoUid.cs"), "server/src/RfidAccess.Server/Data/Migrations/20261201180305_FixDemoUid.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Data/Migrations/20261201213910_CardDeviceBinding.cs"), "server/src/RfidAccess.Server/Data/Migrations/20261201213910_CardDeviceBinding.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Data/Migrations/20261201214107_OfflineEvents.cs"), "server/src/RfidAccess.Server/Data/Migrations/20261201214107_OfflineEvents.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Domain/AccessEvent.cs"), "server/src/RfidAccess.Server/Domain/AccessEvent.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Domain/Card.cs"), "server/src/RfidAccess.Server/Domain/Card.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Domain/Command.cs"), "server/src/RfidAccess.Server/Domain/Command.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Domain/Device.cs"), "server/src/RfidAccess.Server/Domain/Device.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Domain/User.cs"), "server/src/RfidAccess.Server/Domain/User.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Endpoints/DeviceEndpoints.cs"), "server/src/RfidAccess.Server/Endpoints/DeviceEndpoints.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Endpoints/OperatorEndpoints.cs"), "server/src/RfidAccess.Server/Endpoints/OperatorEndpoints.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Services/AccessListHasher.cs"), "server/src/RfidAccess.Server/Services/AccessListHasher.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Services/AccessListService.cs"), "server/src/RfidAccess.Server/Services/AccessListService.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Services/AccessService.cs"), "server/src/RfidAccess.Server/Services/AccessService.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Services/CommandService.cs"), "server/src/RfidAccess.Server/Services/CommandService.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Services/DeviceEventService.cs"), "server/src/RfidAccess.Server/Services/DeviceEventService.cs")

#source-text(path("listing/server/src/RfidAccess.Server/Services/UidNormalizer.cs"), "server/src/RfidAccess.Server/Services/UidNormalizer.cs")

#source-text(path("listing/server/src/RfidAccess.Server/RfidAccess.Server.http"), "server/src/RfidAccess.Server/RfidAccess.Server.http")

#source-text(path("listing/server/dotnet-tools.json"), "server/dotnet-tools.json")
