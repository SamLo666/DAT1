/**
 * Salesians 120th Anniversary - Push-up Challenge
 * Google Apps Script Backend
 * 
 * Instructions:
 * 1. Create a new Google Sheets document
 * 2. Go to Extensions > Apps Script
 * 3. Paste this code into Code.gs
 * 4. Deploy as Web App:
 *    - Execute as: Me
 *    - Who has access: Anyone
 * 5. Copy the deployment URL and use it in your ESP32 code
 */

// Handle GET requests from ESP32 devices
function doGet(e) {
  try {
    var sheet = getOrCreateSheet();
    
    // Get parameters
    var device = e.parameter.device || "Unknown";
    var count = parseInt(e.parameter.count) || 0;
    var timestamp = new Date();
    
    // Log the data
    Logger.log("Device: " + device + ", Count: " + count);
    
    // Append data to sheet
    sheet.appendRow([timestamp, device, count]);
    
    // Calculate total from all devices
    var totalCount = calculateTotalCount(sheet);
    
    // Return success response with total
    return ContentService.createTextOutput(JSON.stringify({
      success: true,
      device: device,
      count: count,
      totalCount: totalCount,
      target: 43800,
      progress: (totalCount / 43800 * 100).toFixed(2) + "%"
    })).setMimeType(ContentService.MimeType.JSON);
    
  } catch (error) {
    Logger.log("Error: " + error.toString());
    return ContentService.createTextOutput(JSON.stringify({
      success: false,
      error: error.toString()
    })).setMimeType(ContentService.MimeType.JSON);
  }
}

// Get or create the data sheet
function getOrCreateSheet() {
  var ss = SpreadsheetApp.getActiveSpreadsheet();
  var sheetName = "PushUpData";
  var sheet = ss.getSheetByName(sheetName);
  
  if (!sheet) {
    // Create new sheet with headers
    sheet = ss.insertSheet(sheetName);
    sheet.appendRow(["Timestamp", "Device", "Count"]);
    sheet.getRange("A1:C1").setFontWeight("bold");
    sheet.setFrozenRows(1);
    
    // Format columns
    sheet.setColumnWidth(1, 150); // Timestamp
    sheet.setColumnWidth(2, 100); // Device
    sheet.setColumnWidth(3, 80);  // Count
  }
  
  return sheet;
}

// Calculate total push-ups from all devices
function calculateTotalCount(sheet) {
  var data = sheet.getDataRange().getValues();
  var total = 0;
  
  // Skip header row
  for (var i = 1; i < data.length; i++) {
    total += parseInt(data[i][2]) || 0;
  }
  
  return total;
}

// Serve HTML dashboard (for bonus chart)
function doGet(e) {
  // Check if requesting dashboard
  if (e.parameter.view === "dashboard") {
    return HtmlService.createHtmlOutputFromFile("Dashboard")
      .setTitle("Push-up Challenge Dashboard")
      .setXFrameOptionsMode(HtmlService.XFrameOptionsMode.ALLOWALL);
  }
  
  // Otherwise handle data upload
  try {
    var sheet = getOrCreateSheet();
    var device = e.parameter.device || "Unknown";
    var count = parseInt(e.parameter.count) || 0;
    var timestamp = new Date();
    
    sheet.appendRow([timestamp, device, count]);
    var totalCount = calculateTotalCount(sheet);
    
    return ContentService.createTextOutput(JSON.stringify({
      success: true,
      device: device,
      count: count,
      totalCount: totalCount,
      target: 43800,
      progress: (totalCount / 43800 * 100).toFixed(2) + "%"
    })).setMimeType(ContentService.MimeType.JSON);
    
  } catch (error) {
    return ContentService.createTextOutput(JSON.stringify({
      success: false,
      error: error.toString()
    })).setMimeType(ContentService.MimeType.JSON);
  }
}

// API to get chart data
function getChartData() {
  var sheet = getOrCreateSheet();
  var data = sheet.getDataRange().getValues();
  var chartData = [];
  
  // Skip header
  for (var i = 1; i < data.length; i++) {
    chartData.push({
      timestamp: data[i][0].toString(),
      device: data[i][1],
      count: data[i][2]
    });
  }
  
  return chartData;
}
