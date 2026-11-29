--[[
    LaViC Params

    Displays LaViC telemetry and custom parameters for the primary selected
    Tacview object. Data is read from the object text property "LaViCPanelData"
    emitted by lavic-tacview-bridge as URI-encoded name/value pairs.
--]]

local Tacview = require("Tacview190")

local AddOnTitle = "LaViC Params"
local DetailPropertyNames = { "LaViCPanelData", "LaViCCustomParams" }
local LivePropertyName = "LaViCPanelLiveData"
local EnabledSettingName = "LaViCParams.Enabled"
local LockFileName = "LaViCParams.active"
local DomainKeyPropertyName = "LaViCDomainKey"
local DomainOwnerAgentIdPropertyName = "LaViCDomainOwnerAgentId"
local DomainOwnerNamePropertyName = "LaViCDomainOwnerName"
local DomainSensorIdPropertyName = "LaViCDomainSensorId"
local DomainLabelPropertyName = "LaViCDomainLabel"
local DomainVisiblePropertyName = "Visible"

_G.LaViCParamsActiveGeneration = (_G.LaViCParamsActiveGeneration or 0) + 1
local AddOnGeneration = _G.LaViCParamsActiveGeneration
local AddOnToken = tostring(os.time()) .. ":" .. tostring(math.random()) .. ":" .. tostring({})

local FontSize = 14
local Margin = 24
local PanelWidth = 460
local PanelPadding = 8
local LineHeight = 15
local PanelBottomPadding = 4
local MaxLineLength = 80
local MinVisibleRows = 4
local ScrollStepRows = 4
local ActiveTokenCheckInterval = 0.5

local PanelEnabled = true
local ParamsMenuId
local TextRenderStateHandle
local BackgroundRenderStateHandle
local BackgroundVertexArrayHandle
local BackgroundWidth
local BackgroundHeight
local DisplayText = ""
local DisplaySignature = ""
local CachedDisplayObjectHandle = nil
local CachedDisplayEncodedParams = ""
local CachedDisplayLiveEncodedParams = ""
local CachedDisplayTargetPageIndex = 0
local CachedDisplayIntelVersion = -1
local CachedDisplayText = ""
local CachedDisplaySignature = ""
local PanelScrollOffset = 0
local LastVisibleRows = 0
local TargetPageIndex = 1
local TargetPageSize = 3
local LastTargetCount = 0
local LastSelectedAgentId = nil
local LastNotifiedRecordSig = ""
local LastNotifiedBridgeUrl = ""
local LastAttemptedAgentId = nil
local LastAttemptedRecordSig = ""
local LastAttemptedBridgeUrl = ""
local LastSelectionBodyFile = ""
local LastSelectionObjectHandle = nil
local LastSelectionCheckAt = 0
local LastSelectionNotifyAt = 0
local LastSelectionRecordSig = ""
local LastSelectionBridgeUrl = ""
local CurrentAgentId = ""
local CurrentRecordSig = ""
local CurrentBridgeUrl = ""
local CurrentBridgeToken = ""
local SelectionCheckInterval = 0.25
local SelectionRetryInterval = 10
local LastDisplayObjectHandle = nil
local LastDisplayUpdateAt = 0
local PanelRefreshInterval = 0.25
local IntelRequestTimeout = 6
local IntelRequestInFlight = false
local IntelRequestFile = ""
local IntelRequestKey = ""
local IntelEncodedParams = ""
local IntelStatusLine = ""
local IntelLastFetchAt = 0
local IntelDataVersion = 0
local IntelNeedsManualRefresh = false
local LastActiveTokenCheckAt = 0
local LastActiveTokenValue = ""
local DomainTextPropertyIndices = {}
local DomainVisiblePropertyIndex = nil
local GetClock
local ClampTargetPage
local FinishIntelRequestIfReady

local IntelSectionNames =
{
    ["Intelligence Targets"] = true,
}

local DetailSectionNames =
{
    ["Sensing Domain"] = true,
    ["Custom Params"] = true,
    ["Intelligence Targets"] = true,
}

local function TargetSectionNumber(sectionName)
    return tonumber(string.match(tostring(sectionName or ""), "^Target%s+(%d+)$"))
end

local function IsIntelSectionName(sectionName)
    if IntelSectionNames[sectionName] then
        return true
    end
    return TargetSectionNumber(sectionName) ~= nil
end

local function IsDetailSectionName(sectionName)
    if DetailSectionNames[sectionName] then
        return true
    end
    return TargetSectionNumber(sectionName) ~= nil
end

local TextRenderState =
{
    color = 0xffffffff,
    blendMode = Tacview.UI.Renderer.BlendMode.Normal,
}

local function GetLockFilePath()
    local tempDir = os.getenv("TEMP") or os.getenv("TMP") or "."
    return tempDir .. "\\" .. LockFileName
end

local function WriteActiveToken()
    local file = io.open(GetLockFilePath(), "w")
    if file then
        file:write(AddOnToken)
        file:close()
    end
end

local function ReadActiveToken()
    local file = io.open(GetLockFilePath(), "r")
    if not file then
        return ""
    end
    local token = file:read("*a") or ""
    file:close()
    return token
end

local function IsCurrentAddOn()
    if _G.LaViCParamsActiveGeneration ~= AddOnGeneration then
        return false
    end

    local now = os.clock()
    if LastActiveTokenValue == "" or now - LastActiveTokenCheckAt >= ActiveTokenCheckInterval then
        LastActiveTokenValue = ReadActiveToken()
        LastActiveTokenCheckAt = now
    end
    return LastActiveTokenValue == AddOnToken
end

local function ReleaseBackground()
    if BackgroundVertexArrayHandle then
        Tacview.UI.Renderer.ReleaseVertexArray(BackgroundVertexArrayHandle)
        BackgroundVertexArrayHandle = nil
    end
end

local function SetPanelSize(width, height)
    if BackgroundWidth == width and BackgroundHeight == height and BackgroundVertexArrayHandle then
        return
    end

    ReleaseBackground()
    BackgroundWidth = width
    BackgroundHeight = height

    local vertexArray =
    {
        0, 0, 0,
        0, -height, 0,
        width, -height, 0,
        0, 0, 0,
        width, 0, 0,
        width, -height, 0,
    }

    BackgroundVertexArrayHandle = Tacview.UI.Renderer.CreateVertexArray(vertexArray)
end

local function PercentDecode(text)
    if not text then
        return ""
    end

    text = string.gsub(text, "+", " ")
    text = string.gsub(text, "%%(%x%x)", function(hex)
        return string.char(tonumber(hex, 16))
    end)
    return text
end

local function ParseParams(encoded)
    local params = {}

    if not encoded or encoded == "" then
        return params
    end

    for pair in string.gmatch(encoded, "([^&]+)") do
        local separator = string.find(pair, "=", 1, true)
        if separator then
            local name = PercentDecode(string.sub(pair, 1, separator - 1))
            local value = PercentDecode(string.sub(pair, separator + 1))
            if name ~= "" and (value ~= "" or name == "__blank") then
                params[#params + 1] = { name = name, value = value }
            end
        end
    end

    return params
end

local function ExtractSelectionParams(encoded)
    local agentId = ""
    local recordSig = ""
    local bridgeUrl = ""
    local bridgeToken = ""

    if not encoded or encoded == "" then
        return agentId, recordSig, bridgeUrl, bridgeToken
    end

    for pair in string.gmatch(encoded, "([^&]+)") do
        local separator = string.find(pair, "=", 1, true)
        if separator then
            local paramName = string.sub(pair, 1, separator - 1)
            local value = nil
            if paramName == "__agentId" then
                value = PercentDecode(string.sub(pair, separator + 1))
                agentId = value
            elseif paramName == "__recordSig" then
                value = PercentDecode(string.sub(pair, separator + 1))
                recordSig = value
            elseif paramName == "__bridgeControlUrl" then
                value = PercentDecode(string.sub(pair, separator + 1))
                bridgeUrl = value
            elseif paramName == "__bridgeControlToken" then
                value = PercentDecode(string.sub(pair, separator + 1))
                bridgeToken = value
            end

            if agentId ~= "" and recordSig ~= "" and bridgeUrl ~= "" and bridgeToken ~= "" then
                break
            end
        end
    end

    return agentId, recordSig, bridgeUrl, bridgeToken
end

local function GetParamValue(params, name)
    for i = 1, #params do
        if params[i].name == name then
            return params[i].value
        end
    end
    return ""
end

local function PercentEncode(text)
    text = tostring(text or "")
    text = string.gsub(text, "([^%w%-%._~])", function(char)
        return string.format("%%%02X", string.byte(char))
    end)
    return text
end

local function ReadTextFile(path)
    local file = io.open(path, "r")
    if not file then
        return nil
    end
    local text = file:read("*a") or ""
    file:close()
    return text
end

local function TouchIntelVersion()
    IntelDataVersion = IntelDataVersion + 1
    LastDisplayUpdateAt = 0
end

local function GetTextPropertySample(objectHandle, absoluteTime, propertyName)
    local propertyIndex = Tacview.Telemetry.GetObjectsTextPropertyIndex(propertyName, false)
    if propertyIndex then
        local encodedParams, sampleIsValid = Tacview.Telemetry.GetTextSample(objectHandle, absoluteTime, propertyIndex)
        if sampleIsValid and encodedParams and encodedParams ~= "" then
            return encodedParams, true
        end
    end

    return "", false
end

local function IsValidPropertyIndex(propertyIndex)
    return propertyIndex ~= nil and propertyIndex ~= Tacview.Telemetry.InvalidPropertyIndex
end

local function ResetSensingDomainPropertyIndices()
    DomainTextPropertyIndices = {}
    DomainVisiblePropertyIndex = nil
end

local function GetDomainTextPropertyIndex(propertyName)
    local propertyIndex = DomainTextPropertyIndices[propertyName]
    if not IsValidPropertyIndex(propertyIndex) then
        propertyIndex = Tacview.Telemetry.GetObjectsTextPropertyIndex(propertyName, false)
        if IsValidPropertyIndex(propertyIndex) then
            DomainTextPropertyIndices[propertyName] = propertyIndex
        end
    end
    return propertyIndex
end

local function GetDomainTextSample(objectHandle, absoluteTime, propertyName)
    local propertyIndex = GetDomainTextPropertyIndex(propertyName)
    if not IsValidPropertyIndex(propertyIndex) then
        return ""
    end

    local value, sampleIsValid = Tacview.Telemetry.GetTextSample(objectHandle, absoluteTime, propertyIndex)
    if sampleIsValid and value then
        return tostring(value)
    end
    return ""
end

local function GetDomainVisiblePropertyIndex()
    if not IsValidPropertyIndex(DomainVisiblePropertyIndex) then
        DomainVisiblePropertyIndex = Tacview.Telemetry.GetObjectsNumericPropertyIndex(DomainVisiblePropertyName, true)
    end
    return DomainVisiblePropertyIndex
end

local function GetDomainVisibility(objectHandle, absoluteTime)
    local propertyIndex = GetDomainVisiblePropertyIndex()
    if not IsValidPropertyIndex(propertyIndex) then
        return false
    end

    local value, sampleIsValid = Tacview.Telemetry.GetNumericSample(objectHandle, absoluteTime, propertyIndex)
    return sampleIsValid and tonumber(value) ~= nil and tonumber(value) > 0
end

local function DomainOwnerTitle(ownerName, ownerAgentId)
    if ownerName == "" then
        if ownerAgentId ~= "" then
            return "agentId " .. ownerAgentId
        end
        return "Unknown entity"
    end

    if ownerAgentId == "" then
        return ownerName
    end

    local idSuffix = ownerAgentId
    if string.len(idSuffix) > 8 then
        idSuffix = string.sub(idSuffix, -8)
    end
    return ownerName .. " (" .. idSuffix .. ")"
end

local function CollectSensingDomains()
    local absoluteTime = Tacview.Context.GetAbsoluteTime()
    local groupsByOwner = {}
    local groups = {}
    local objectCount = Tacview.Telemetry.GetObjectCount()

    for objectIndex = 0, objectCount - 1 do
        local objectHandle = Tacview.Telemetry.GetObjectHandleByIndex(objectIndex)
        if objectHandle and objectHandle ~= 0 then
            local domainKey = GetDomainTextSample(objectHandle, absoluteTime, DomainKeyPropertyName)
            if domainKey ~= "" then
                local ownerAgentId = GetDomainTextSample(objectHandle, absoluteTime, DomainOwnerAgentIdPropertyName)
                local ownerName = GetDomainTextSample(objectHandle, absoluteTime, DomainOwnerNamePropertyName)
                local ownerKey = ownerAgentId ~= "" and ownerAgentId or ownerName
                if ownerKey == "" then
                    ownerKey = domainKey
                end

                local group = groupsByOwner[ownerKey]
                if not group then
                    group =
                    {
                        key = ownerKey,
                        title = DomainOwnerTitle(ownerName, ownerAgentId),
                        domains = {},
                    }
                    groupsByOwner[ownerKey] = group
                    groups[#groups + 1] = group
                end

                local sensorId = GetDomainTextSample(objectHandle, absoluteTime, DomainSensorIdPropertyName)
                local label = GetDomainTextSample(objectHandle, absoluteTime, DomainLabelPropertyName)
                if label == "" then
                    label = sensorId ~= "" and ("Sensor " .. sensorId) or domainKey
                end

                group.domains[#group.domains + 1] =
                {
                    key = domainKey,
                    label = label,
                    objectHandle = objectHandle,
                    visible = GetDomainVisibility(objectHandle, absoluteTime),
                }
            end
        end
    end

    table.sort(groups, function(left, right)
        if left.title == right.title then
            return left.key < right.key
        end
        return left.title < right.title
    end)
    for i = 1, #groups do
        table.sort(groups[i].domains, function(left, right)
            if left.label == right.label then
                return left.key < right.key
            end
            return left.label < right.label
        end)
    end

    return groups
end

local function SetSensingDomainVisible(objectHandle, visible)
    if not IsCurrentAddOn() or not objectHandle or objectHandle == 0 then
        return
    end

    local propertyIndex = GetDomainVisiblePropertyIndex()
    if IsValidPropertyIndex(propertyIndex) then
        Tacview.Telemetry.SetNumericSample(
            objectHandle,
            Tacview.Context.GetAbsoluteTime(),
            propertyIndex,
            visible and 1 or 0
        )
    end
end

local function CreateSensingDomainToggle(objectHandle, nextVisible)
    return function()
        SetSensingDomainVisible(objectHandle, nextVisible)
    end
end

local function OnEmptySensingDomainMenu()
end

function OnSensingDomainContextMenu(contextMenuId, objectHandle)
    if not IsCurrentAddOn() then
        return
    end

    ResetSensingDomainPropertyIndices()
    local rootMenuId = Tacview.UI.Menus.AddMenu(contextMenuId, "LaViC Sensing Domains")
    local groups = CollectSensingDomains()
    if #groups == 0 then
        if Tacview.UI.Menus.AddCommand then
            Tacview.UI.Menus.AddCommand(rootMenuId, "No sensing domains", OnEmptySensingDomainMenu)
        else
            Tacview.UI.Menus.AddOption(rootMenuId, "No sensing domains", false, OnEmptySensingDomainMenu)
        end
        return
    end

    for groupIndex = 1, #groups do
        local group = groups[groupIndex]
        local groupMenuId = Tacview.UI.Menus.AddMenu(rootMenuId, group.title)
        for domainIndex = 1, #group.domains do
            local domain = group.domains[domainIndex]
            Tacview.UI.Menus.AddOption(
                groupMenuId,
                domain.label,
                domain.visible,
                CreateSensingDomainToggle(domain.objectHandle, not domain.visible)
            )
        end
    end
end

local function GetPanelSample(objectHandle, absoluteTime)
    for i = 1, #DetailPropertyNames do
        local encodedParams, sampleIsValid = GetTextPropertySample(objectHandle, absoluteTime, DetailPropertyNames[i])

        if sampleIsValid then
            return encodedParams, true
        end
    end

    return "", false
end

local function GetLivePanelSample(objectHandle, absoluteTime)
    return GetTextPropertySample(objectHandle, absoluteTime, LivePropertyName)
end

local function Truncate(text, maxLength)
    if not text then
        return ""
    end
    if string.len(text) <= maxLength then
        return text
    end
    return string.sub(text, 1, maxLength - 3) .. "..."
end

local function AddWrappedLine(lines, text, maxLength)
    text = tostring(text or "")
    maxLength = math.max(8, maxLength or MaxLineLength)
    if string.len(text) <= maxLength then
        lines[#lines + 1] = text
        return
    end

    local first = true
    while string.len(text) > maxLength do
        local chunk = string.sub(text, 1, maxLength)
        lines[#lines + 1] = first and chunk or ("  " .. chunk)
        text = string.sub(text, maxLength + 1)
        first = false
    end
    if text ~= "" then
        lines[#lines + 1] = first and text or ("  " .. text)
    end
end

local function AddBlankLine(lines)
    if #lines > 0 and lines[#lines] ~= "" then
        lines[#lines + 1] = ""
    end
end

local function AddParamLine(lines, param)
    if string.sub(param.name, 1, 2) == "__" and param.name ~= "__blank" and param.name ~= "__section" then
        return
    elseif param.name == "__blank" or param.name == "__section" then
        AddBlankLine(lines)
    else
        AddWrappedLine(lines, param.name .. ": " .. param.value, MaxLineLength)
    end
end

ClampTargetPage = function()
    local maxPage = math.max(1, math.ceil(LastTargetCount / TargetPageSize))
    if TargetPageIndex < 1 then
        TargetPageIndex = 1
    elseif TargetPageIndex > maxPage then
        TargetPageIndex = maxPage
    end
end

local function UpdateTargetPaging(params)
    local targetCount = tonumber(GetParamValue(params, "Target Count"))
    if targetCount then
        LastTargetCount = math.max(0, math.floor(targetCount))
    else
        LastTargetCount = 0
    end

    local pageSize = tonumber(GetParamValue(params, "__targetPageSize"))
    if pageSize and pageSize >= 1 then
        TargetPageSize = math.max(1, math.floor(pageSize))
    end

    ClampTargetPage()
end

local function CurrentTargetPageText()
    local maxPage = math.max(1, math.ceil(LastTargetCount / TargetPageSize))
    return tostring(TargetPageIndex) .. "/" .. tostring(maxPage)
end

local function FilterTargetPageParams(params)
    if LastTargetCount <= TargetPageSize then
        return params
    end

    local filtered = {}
    local firstTarget = (TargetPageIndex - 1) * TargetPageSize + 1
    local lastTarget = firstTarget + TargetPageSize - 1
    local includeCurrentSection = true

    for i = 1, #params do
        local param = params[i]
        if param.name == "__section" then
            local targetNumber = TargetSectionNumber(param.value)
            if targetNumber then
                includeCurrentSection = targetNumber >= firstTarget and targetNumber <= lastTarget
                if includeCurrentSection then
                    filtered[#filtered + 1] = param
                end
            else
                includeCurrentSection = true
                filtered[#filtered + 1] = param
            end
        elseif param.name == "Target Page" then
            if includeCurrentSection then
                filtered[#filtered + 1] = { name = param.name, value = CurrentTargetPageText() }
            end
        elseif includeCurrentSection then
            filtered[#filtered + 1] = param
        end
    end

    return filtered
end

local function AddIntelLines(lines)
    -- Page changes are user-triggered only; normal selection and frame updates
    -- stay read-only so real-time telemetry does not block the Tacview UI.
    if IntelStatusLine ~= "" then
        AddBlankLine(lines)
        AddWrappedLine(lines, IntelStatusLine, MaxLineLength)
    end
end

local function CopyParams(params)
    local copy = {}
    for i = 1, #params do
        copy[#copy + 1] = { name = params[i].name, value = params[i].value }
    end
    return copy
end

local function MergeLiveAndDetailParams(liveParams, detailParams)
    if #liveParams == 0 then
        return CopyParams(detailParams)
    end
    if #detailParams == 0 then
        return CopyParams(liveParams)
    end

    local merged = CopyParams(liveParams)
    local inSlowSection = false
    for i = 1, #detailParams do
        local param = detailParams[i]
        if param.name == "__section" then
            inSlowSection = IsDetailSectionName(param.value)
        end
        if inSlowSection then
            merged[#merged + 1] = { name = param.name, value = param.value }
        end
    end

    return merged
end

local function ReplaceIntelParams(params, intelParams)
    if #intelParams == 0 then
        return params
    end

    local merged = {}
    local inIntelSection = false
    for i = 1, #params do
        local param = params[i]
        if param.name == "__section" then
            inIntelSection = IsIntelSectionName(param.value)
            if not inIntelSection then
                merged[#merged + 1] = param
            end
        elseif not inIntelSection then
            merged[#merged + 1] = param
        end
    end

    for i = 1, #intelParams do
        merged[#merged + 1] = intelParams[i]
    end
    return merged
end

local function BuildDisplayText(objectHandle)
    if not objectHandle then
        return "LaViC Params\n\nSelect an object", "no-selection"
    end

    if FinishIntelRequestIfReady then
        FinishIntelRequestIfReady()
    end

    local objectName = Tacview.Telemetry.GetCurrentShortName(objectHandle) or "Selected object"
    local absoluteTime = Tacview.Context.GetAbsoluteTime()
    local encodedParams, sampleIsValid = GetPanelSample(objectHandle, absoluteTime)
    local liveEncodedParams, liveSampleIsValid = GetLivePanelSample(objectHandle, absoluteTime)

    if (not sampleIsValid or not encodedParams or encodedParams == "") and
       (not liveSampleIsValid or not liveEncodedParams or liveEncodedParams == "") then
        return "LaViC Params\n" .. Truncate(objectName, 50) .. "\n------------------------------\nNo panel data", "no-data:" .. tostring(objectHandle)
    end

    if objectHandle == CachedDisplayObjectHandle and
       encodedParams == CachedDisplayEncodedParams and
       liveEncodedParams == CachedDisplayLiveEncodedParams and
       TargetPageIndex == CachedDisplayTargetPageIndex and
       IntelDataVersion == CachedDisplayIntelVersion then
        return CachedDisplayText, CachedDisplaySignature
    end

    local detailParams = ParseParams(encodedParams)
    local liveParams = ParseParams(liveEncodedParams)
    local params = MergeLiveAndDetailParams(liveParams, detailParams)
    UpdateTargetPaging(params)
    local baseAgentId = GetParamValue(params, "__agentId")
    local baseRecordSig = GetParamValue(params, "__recordSig")
    local expectedIntelKey = tostring(baseRecordSig) .. ":" .. tostring(baseAgentId) .. ":" .. tostring(TargetPageIndex) .. ":" .. tostring(TargetPageSize)
    if TargetPageIndex > 1 and IntelEncodedParams ~= "" and IntelRequestKey == expectedIntelKey then
        params = ReplaceIntelParams(params, ParseParams(IntelEncodedParams))
    end
    if #params == 0 then
        return "LaViC Params\n" .. Truncate(objectName, 50) .. "\n------------------------------\nNo panel data", "no-data:" .. tostring(objectHandle)
    end
    UpdateTargetPaging(params)
    params = FilterTargetPageParams(params)

    local lines = {}
    local agentId = ""
    local recordSig = ""
    local bridgeUrl = ""
    local bridgeToken = ""

    for i = 1, #params do
        local param = params[i]
        if param.name == "__agentId" then
            agentId = param.value
        elseif param.name == "__recordSig" then
            recordSig = param.value
        elseif param.name == "__bridgeControlUrl" then
            bridgeUrl = param.value
        elseif param.name == "__bridgeControlToken" then
            bridgeToken = param.value
        end
    end
    CurrentAgentId = agentId
    CurrentRecordSig = recordSig
    CurrentBridgeUrl = bridgeUrl
    CurrentBridgeToken = bridgeToken

    local signature = tostring(recordSig) .. ":" .. tostring(agentId) .. ":" .. tostring(objectHandle)

    for i = 1, #params do
        AddParamLine(lines, params[i])
    end

    AddIntelLines(lines)

    local text = table.concat(lines, "\n")
    CachedDisplayObjectHandle = objectHandle
    CachedDisplayEncodedParams = encodedParams
    CachedDisplayLiveEncodedParams = liveEncodedParams
    CachedDisplayTargetPageIndex = TargetPageIndex
    CachedDisplayIntelVersion = IntelDataVersion
    CachedDisplayText = text
    CachedDisplaySignature = signature
    return text, signature
end

local function JsonEscape(text)
    text = tostring(text or "")
    text = string.gsub(text, "\\", "\\\\")
    text = string.gsub(text, "\"", "\\\"")
    text = string.gsub(text, "\n", "\\n")
    text = string.gsub(text, "\r", "\\r")
    return text
end

local function NormalizeBridgeUrl(url)
    url = tostring(url or "")
    url = string.gsub(url, "/+$", "")
    return url
end

local function ClearIntelState(statusLine, resetTargetCount)
    if IntelRequestFile ~= "" then
        os.remove(IntelRequestFile)
    end
    IntelRequestInFlight = false
    IntelRequestFile = ""
    IntelRequestKey = ""
    IntelEncodedParams = ""
    IntelStatusLine = statusLine or ""
    IntelLastFetchAt = 0
    IntelNeedsManualRefresh = false
    if resetTargetCount then
        LastTargetCount = 0
    end
    TouchIntelVersion()
end

local function TempFilePath(prefix)
    local tempDir = os.getenv("TEMP") or os.getenv("TMP") or "."
    return tempDir .. "\\" .. prefix .. "_" .. tostring(os.time()) .. "_" .. tostring(math.random(1000000)) .. ".txt"
end

local function QuoteCommandArgument(text)
    text = tostring(text or "")
    text = string.gsub(text, "\"", "\\\"")
    return "\"" .. text .. "\""
end

local function BuildIntelRequestUrl(bridgeUrl, recordSig, agentId)
    bridgeUrl = NormalizeBridgeUrl(bridgeUrl)
    if bridgeUrl == "" or recordSig == "" or agentId == "" then
        return ""
    end

    return bridgeUrl ..
        "/api/sessions/intel-targets?recordSig=" .. PercentEncode(recordSig) ..
        "&agentId=" .. PercentEncode(agentId) ..
        "&page=" .. tostring(TargetPageIndex) ..
        "&pageSize=" .. tostring(TargetPageSize)
end

local function StartIntelRequest(agentId, recordSig, bridgeUrl, bridgeToken)
    local url = BuildIntelRequestUrl(bridgeUrl, recordSig, agentId)
    if url == "" or bridgeToken == "" then
        IntelEncodedParams = ""
        IntelStatusLine = "Target page unavailable: bridge credentials missing"
        IntelRequestInFlight = false
        TouchIntelVersion()
        return false
    end

    local key = tostring(recordSig) .. ":" .. tostring(agentId) .. ":" .. tostring(TargetPageIndex) .. ":" .. tostring(TargetPageSize)
    if IntelRequestInFlight and IntelRequestKey == key then
        return true
    end

    if IntelRequestFile ~= "" then
        os.remove(IntelRequestFile)
    end
    IntelRequestFile = TempFilePath("lavic_targets")
    IntelRequestKey = key
    IntelEncodedParams = ""
    IntelStatusLine = "Target page loading..."
    IntelNeedsManualRefresh = false
    IntelLastFetchAt = GetClock()
    IntelRequestInFlight = true

    local command =
        "cmd /C start \"\" /B curl.exe -fsS --max-time " .. tostring(IntelRequestTimeout) ..
        " -o " .. QuoteCommandArgument(IntelRequestFile) ..
        " -H " .. QuoteCommandArgument("X-Tacview-Control-Token: " .. bridgeToken) ..
        " " .. QuoteCommandArgument(url)
    os.execute(command)
    TouchIntelVersion()
    return true
end

FinishIntelRequestIfReady = function()
    if not IntelRequestInFlight or IntelRequestFile == "" then
        return
    end

    local text = ReadTextFile(IntelRequestFile)
    local now = GetClock()
    if text == nil then
        if now - IntelLastFetchAt > IntelRequestTimeout then
            IntelRequestInFlight = false
            IntelStatusLine = "Intelligence Targets: request timeout"
            TouchIntelVersion()
        end
        return
    end

    os.remove(IntelRequestFile)
    IntelRequestInFlight = false
    IntelRequestFile = ""
    IntelEncodedParams = string.gsub(text or "", "%s+$", "")
    IntelStatusLine = ""
    IntelNeedsManualRefresh = false

    local params = ParseParams(IntelEncodedParams)
    local count = tonumber(GetParamValue(params, "Target Count"))
    if count then
        LastTargetCount = count
        ClampTargetPage()
    end
    TouchIntelVersion()
end

local function UpdateIntelFetch(agentId, recordSig, bridgeUrl)
    FinishIntelRequestIfReady()

    if agentId == "" or recordSig == "" or bridgeUrl == "" then
        if IntelEncodedParams ~= "" or IntelStatusLine ~= "" or IntelRequestInFlight then
            ClearIntelState("")
        end
        return
    end

    local key = tostring(recordSig) .. ":" .. tostring(agentId) .. ":" .. tostring(TargetPageIndex) .. ":" .. tostring(TargetPageSize)
    if IntelRequestInFlight and IntelRequestKey == key then
        return
    end

    if IntelRequestKey ~= key then
        IntelEncodedParams = ""
        IntelStatusLine = ""
        IntelRequestInFlight = false
        IntelNeedsManualRefresh = true
        if IntelRequestFile ~= "" then
            os.remove(IntelRequestFile)
            IntelRequestFile = ""
        end
        IntelRequestKey = key
        LastTargetCount = 0
        TouchIntelVersion()
    end
end

local function PostSelectionWithCurl(endpoint, body)
    return false
end

local function PostSelection(bridgeUrl, recordSig, agentId)
    return false
end

GetClock = function()
    return os.clock()
end

local function NotifySelection(objectHandle)
    local now = GetClock()
    local agentId = ""
    local recordSig = LastSelectionRecordSig
    local bridgeUrl = LastSelectionBridgeUrl
    local bridgeToken = CurrentBridgeToken

    if objectHandle == LastSelectionObjectHandle and now - LastSelectionCheckAt < SelectionCheckInterval then
        return
    end
    LastSelectionObjectHandle = objectHandle
    LastSelectionCheckAt = now

    if objectHandle then
        local absoluteTime = Tacview.Context.GetAbsoluteTime()
        local encodedParams, sampleIsValid = GetPanelSample(objectHandle, absoluteTime)
        if sampleIsValid then
            agentId, recordSig, bridgeUrl, bridgeToken = ExtractSelectionParams(encodedParams)
        end
    end

    CurrentAgentId = agentId
    CurrentRecordSig = recordSig
    CurrentBridgeUrl = bridgeUrl
    CurrentBridgeToken = bridgeToken

    if recordSig ~= "" then LastSelectionRecordSig = recordSig end
    if bridgeUrl ~= "" then LastSelectionBridgeUrl = bridgeUrl end

    local selectionChanged =
        agentId ~= LastSelectedAgentId or
        LastSelectionRecordSig ~= LastNotifiedRecordSig or
        LastSelectionBridgeUrl ~= LastNotifiedBridgeUrl
    local sameAttempt =
        agentId == LastAttemptedAgentId and
        LastSelectionRecordSig == LastAttemptedRecordSig and
        LastSelectionBridgeUrl == LastAttemptedBridgeUrl
    local canAttempt = (not sameAttempt) or now - LastSelectionNotifyAt >= SelectionRetryInterval

    if selectionChanged and canAttempt then
        local ok = PostSelection(LastSelectionBridgeUrl, LastSelectionRecordSig, agentId)
        LastSelectionNotifyAt = now
        LastAttemptedAgentId = agentId
        LastAttemptedRecordSig = LastSelectionRecordSig
        LastAttemptedBridgeUrl = LastSelectionBridgeUrl
        if ok then
            LastSelectedAgentId = agentId
            LastNotifiedRecordSig = LastSelectionRecordSig
            LastNotifiedBridgeUrl = LastSelectionBridgeUrl
        end
    end
end

local function SplitLines(text)
    local lines = {}
    text = text or ""
    for line in string.gmatch(text .. "\n", "([^\n]*)\n") do
        lines[#lines + 1] = line
    end
    if #lines == 0 then
        lines[1] = ""
    end
    return lines
end

local function ClampPanelScroll()
    local lines = SplitLines(DisplayText)
    local visibleRows = LastVisibleRows
    if visibleRows <= 0 then
        visibleRows = 30
    end

    local maxOffset = #lines - visibleRows
    if maxOffset < 0 then
        maxOffset = 0
    end
    if PanelScrollOffset < 0 then
        PanelScrollOffset = 0
    elseif PanelScrollOffset > maxOffset then
        PanelScrollOffset = maxOffset
    end
end

local function ScrollPanelBy(delta)
    PanelScrollOffset = PanelScrollOffset + delta
    ClampPanelScroll()
end

function OnScrollTop()
    PanelScrollOffset = 0
end

function OnScrollUp()
    ScrollPanelBy(-ScrollStepRows)
end

function OnScrollDown()
    ScrollPanelBy(ScrollStepRows)
end

function OnScrollPageUp()
    ScrollPanelBy(-math.max(MinVisibleRows, LastVisibleRows - 2))
end

function OnScrollPageDown()
    ScrollPanelBy(math.max(MinVisibleRows, LastVisibleRows - 2))
end

function OnTargetFirstPage()
    TargetPageIndex = 1
    PanelScrollOffset = 0
    LastDisplayUpdateAt = 0
    ClearIntelState("", false)
end

function OnTargetPreviousPage()
    TargetPageIndex = TargetPageIndex - 1
    ClampTargetPage()
    PanelScrollOffset = 0
    LastDisplayUpdateAt = 0
    if TargetPageIndex <= 1 then
        ClearIntelState("", false)
    else
        StartIntelRequest(CurrentAgentId, CurrentRecordSig, CurrentBridgeUrl, CurrentBridgeToken)
    end
end

function OnTargetNextPage()
    TargetPageIndex = TargetPageIndex + 1
    ClampTargetPage()
    PanelScrollOffset = 0
    LastDisplayUpdateAt = 0
    if TargetPageIndex > 1 then
        StartIntelRequest(CurrentAgentId, CurrentRecordSig, CurrentBridgeUrl, CurrentBridgeToken)
    end
end

function OnTargetRefresh()
    PanelScrollOffset = 0
    LastDisplayUpdateAt = 0
    if TargetPageIndex > 1 then
        StartIntelRequest(CurrentAgentId, CurrentRecordSig, CurrentBridgeUrl, CurrentBridgeToken)
    else
        ClearIntelState("", false)
    end
end

local function AddMenuAction(menuId, title, callback)
    if Tacview.UI.Menus.AddCommand then
        return Tacview.UI.Menus.AddCommand(menuId, title, callback)
    end
    return Tacview.UI.Menus.AddOption(menuId, title, false, callback)
end

function OnMenuTogglePanel()
    PanelEnabled = not PanelEnabled
    Tacview.AddOns.Current.Settings.SetBoolean(EnabledSettingName, PanelEnabled)
    Tacview.UI.Menus.SetOption(ParamsMenuId, PanelEnabled)
end

function OnUpdate()
    if not IsCurrentAddOn() then
        return
    end

    local objectHandle = Tacview.Context.GetSelectedObject(0)
    if PanelEnabled then
        local now = GetClock()
        if objectHandle ~= LastDisplayObjectHandle then
            TargetPageIndex = 1
            ClearIntelState("", true)
            PanelScrollOffset = 0
        end
        if objectHandle ~= LastDisplayObjectHandle or DisplayText == "" or now - LastDisplayUpdateAt >= PanelRefreshInterval then
            local nextText, nextSignature = BuildDisplayText(objectHandle)
            if nextSignature ~= DisplaySignature then
                PanelScrollOffset = 0
                TargetPageIndex = 1
                DisplaySignature = nextSignature
            end
            DisplayText = nextText
            LastDisplayObjectHandle = objectHandle
            LastDisplayUpdateAt = now
            ClampPanelScroll()
        end
    else
        DisplayText = ""
        DisplaySignature = ""
        PanelScrollOffset = 0
        LastDisplayObjectHandle = nil
    end
end

local function EnsureRendererState()
    if not TextRenderStateHandle then
        TextRenderStateHandle = Tacview.UI.Renderer.CreateRenderState(TextRenderState)
    end

    if not BackgroundRenderStateHandle then
        BackgroundRenderStateHandle = Tacview.UI.Renderer.CreateRenderState({ color = 0xff202020 })
    end
end

local function DrawTextBox(x, y, width, text)
    if text == "" then
        return
    end

    EnsureRendererState()
    local renderer = Tacview.UI.Renderer
    local lines = SplitLines(text)
    local availableHeight = renderer.GetHeight() - Margin * 2
    local maxVisibleRows = math.floor((availableHeight - PanelPadding * 2 - PanelBottomPadding) / LineHeight)
    if maxVisibleRows < MinVisibleRows then
        maxVisibleRows = MinVisibleRows
    end
    local visibleRows = math.min(#lines, maxVisibleRows)
    LastVisibleRows = visibleRows
    ClampPanelScroll()

    local panelHeight = PanelPadding * 2 + visibleRows * LineHeight + PanelBottomPadding
    SetPanelSize(width, panelHeight)

    renderer.DrawUIVertexArray({ x = x, y = y, scale = 1 }, BackgroundRenderStateHandle, BackgroundVertexArrayHandle)
    for i = 1, visibleRows do
        local line = lines[PanelScrollOffset + i] or ""
        renderer.Print({ x = x + PanelPadding, y = y - PanelPadding - FontSize - (i - 1) * LineHeight, scale = FontSize }, TextRenderStateHandle, line)
    end

    -- Tacview keeps mouse-wheel input for scene zoom. Scrolling is exposed via
    -- the LaViC Params menu actions instead of a mouse-driven scrollbar.
end

function OnDrawTransparentUI()
    if not IsCurrentAddOn() then
        return
    end

    local renderer = Tacview.UI.Renderer
    local topY = renderer.GetHeight() - Margin

    if PanelEnabled and DisplayText ~= "" then
        DrawTextBox(renderer.GetWidth() - PanelWidth - Margin, topY, PanelWidth, DisplayText)
    end
end

function OnShutdown()
    if IsCurrentAddOn() then
        ReleaseBackground()
    end
end

function OnDocumentUnload()
    ResetSensingDomainPropertyIndices()
end

function Initialize()
    WriteActiveToken()

    Tacview.AddOns.Current.SetTitle(AddOnTitle)
    Tacview.AddOns.Current.SetVersion("1.0.0")
    Tacview.AddOns.Current.SetAuthor("LaViC")
    Tacview.AddOns.Current.SetNotes("Displays LaViC custom parameters for the selected object.")

    PanelEnabled = Tacview.AddOns.Current.Settings.GetBoolean(EnabledSettingName, PanelEnabled)

    local menuId = Tacview.UI.Menus.AddMenu(nil, AddOnTitle)
    ParamsMenuId = Tacview.UI.Menus.AddOption(menuId, "Display parameter panel", PanelEnabled, OnMenuTogglePanel)
    AddMenuAction(menuId, "Target first page", OnTargetFirstPage)
    AddMenuAction(menuId, "Target previous page", OnTargetPreviousPage)
    AddMenuAction(menuId, "Target next page", OnTargetNextPage)
    AddMenuAction(menuId, "Panel scroll up", OnScrollUp)
    AddMenuAction(menuId, "Panel scroll down", OnScrollDown)
    AddMenuAction(menuId, "Panel page up", OnScrollPageUp)
    AddMenuAction(menuId, "Panel page down", OnScrollPageDown)
    AddMenuAction(menuId, "Panel scroll top", OnScrollTop)

    Tacview.Events.Update.RegisterListener(OnUpdate)
    Tacview.Events.DrawTransparentUI.RegisterListener(OnDrawTransparentUI)
    if Tacview.UI.Renderer.ContextMenu and Tacview.UI.Renderer.ContextMenu.RegisterListener then
        Tacview.UI.Renderer.ContextMenu.RegisterListener(OnSensingDomainContextMenu)
    end
    if Tacview.Events.DocumentUnload and Tacview.Events.DocumentUnload.RegisterListener then
        Tacview.Events.DocumentUnload.RegisterListener(OnDocumentUnload)
    end
    if Tacview.Events.Shutdown and Tacview.Events.Shutdown.RegisterListener then
        Tacview.Events.Shutdown.RegisterListener(OnShutdown)
    end
end

Initialize()
