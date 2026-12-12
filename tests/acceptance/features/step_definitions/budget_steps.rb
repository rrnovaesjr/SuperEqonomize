require 'bigdecimal'

module BudgetSteps
  def monetary_amount(text)
    amount = text.to_s.match(/\A\s*(?:EUR|€)?\s*([+-]?\d+(?:\.\d+)?)\s*(?:EUR|€)?\s*\z/)
    raise "Expected a euro amount, got #{text.inspect}" unless amount

    BigDecimal(amount[1])
  end

  def draft_expense(amount, description)
    @application.fill_expense(description, monetary_amount(amount).to_s('F'))
  end

  def record_expense(amount, description)
    draft_expense(amount, description)
    @application.close_expense_dialog('OK')
  end

  def expenses_named(description, wait_for_posting: false)
    rows = @application.view_rows('Expenses', 'Cost') do |items|
      !wait_for_posting || items.any? { |row| row['Description'] == description }
    end
    rows.select { |row| row['Description'] == description }
  end

  def expect_amount(actual, expected, description)
    return if monetary_amount(actual) == monetary_amount(expected)

    raise "#{description}: expected #{expected}, got #{actual.inspect}"
  end
end

World(BudgetSteps)

Given('a saved household budget') do
  @budget_file = 'Household.eqz'
end

When('I open the household budget') do
  @application = DesktopApplication.new
  @application.start(@budget_file, driver: true)
end

Then('the window title identifies {string} and {string}') do |document, application|
  title = @application.window_title
  unless title.include?(document) && title.include?(application)
    raise "Expected #{document.inspect} and #{application.inspect} in the window title, got #{title.inspect}"
  end
end

Then('the accounts view shows these balances:') do |expected|
  balances = expected.hashes
  names = balances.map { |row| row.fetch('Account') }
  accounts = @application.view_rows('Accounts & Categories', 'Account / Category') do |rows|
    (names - rows.map { |row| row['Account / Category'] }).empty?
  end
  balances.each do |row|
    name = row.fetch('Account')
    account = accounts.find { |item| item['Account / Category'] == name }
    expect_amount(account['Total'], row.fetch('Balance'), "#{name} balance")
  end
end

Given('a budget is open with EUR 250.00 in "Checking" and a "Groceries" expense category') do
  @application = DesktopApplication.new
  @application.start('Expenses.eqz', driver: true)
end

When('I record an expense of {string} described as {string}') do |amount, description|
  record_expense(amount, description)
end

Given('I have recorded and saved an expense of {string} described as {string}') do |amount, description|
  record_expense(amount, description)
  @application.save
end

When('I reopen the saved budget in a fresh application instance') do
  @application.reopen
end

Given('I have drafted an expense of {string} described as {string}') do |amount, description|
  draft_expense(amount, description)
end

When('I cancel the draft expense') do
  @application.close_expense_dialog('Cancel')
end

Then('the Expenses view shows exactly one {string} expense:') do |description, table|
  expenses = expenses_named(description, wait_for_posting: true)
  raise "Expected one #{description.inspect} expense, found #{expenses.size}" unless expenses.size == 1

  expense = expenses.first
  expected = table.hashes.first
  unless expense['From Account'] == expected.fetch('Account') && expense['Category'] == expected.fetch('Category')
    raise "Unexpected account or category for #{description.inspect}: #{expense.inspect}"
  end
  expect_amount(expense['Cost'], expected.fetch('Amount'), "#{description} expense")
end

Then('the Expenses view contains no {string} expense') do |description|
  raise "Unexpected #{description.inspect} expense" unless expenses_named(description).empty?
end
